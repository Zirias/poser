#define _POSIX_C_SOURCE 200112L

#include "ipaddr.h"

#include <ctype.h>
#include <errno.h>
#include <poser/core/proto.h>
#include <poser/core/util.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>

#undef IPA_NO_ATOMICS
#if defined(NO_ATOMICS) || defined (__STDC_NO_ATOMICS__)
#  define IPA_NO_ATOMICS
#else
#  include <stdatomic.h>
#  if ATOMIC_INT_LOCK_FREE != 2
#    define IPA_NO_ATOMICS
#  endif
#endif

#ifdef IPA_NO_ATOMICS
#  include <pthread.h>
#endif

struct PSC_IpAddr
{
#ifdef IPA_NO_ATOMICS
    pthread_mutex_t reflock;
    unsigned refcnt;
#else
    atomic_uint refcnt;
#endif
    PSC_Proto proto;
    unsigned prefixlen;
    int port;
    uint8_t data[16];
    char str[44];
};

static int parsev4(uint8_t *data, const char *buf)
{
    uint8_t v4dat[4] = { 0 };
    const char *bufp = buf;
    for (int i = 0; i < 4; ++i)
    {
	errno = 0;
	char *endp = 0;
	long byte = strtol(bufp, &endp, 10);
	if (!endp || endp == bufp || endp - bufp > 3
		|| *endp != (i == 3 ? 0 : '.') || errno == ERANGE
		|| byte < 0 || byte > 255) return -1;
	v4dat[i] = byte;
	if (*bufp == '0' && ++bufp != endp) return -1; // reject leading 0
	while (bufp != endp)
	{
	    // reject non-digit characters
	    if (!isdigit((unsigned char)*bufp)) return -1;
	    ++bufp;
	}
	++bufp;
    }
    memcpy(data + 12, v4dat, 4);
    return 0;
}

static int parsev6(uint8_t *data, const char *buf)
{
    uint8_t taildat[16] = { 0 };
    int len = 0;
    int taillen = -1;
    int explen = 16;

    char *v4part = strrchr(buf, ':');
    if (v4part && v4part[1] && strchr(v4part+1, '.'))
    {
	if (v4part > buf && *(v4part-1) != ':') *v4part = 0;
	if (parsev4(data, ++v4part) != 0) return -1;
	*v4part = 0;
	explen = 12;
    }

    while (*buf)
    {
	// skip single `:` only where allowed
	if ((len > 0 || taillen > 0) && *buf
		&& *buf == ':' && buf[1] != ':') ++buf;

	if (taillen < 0 && buf[0] == ':' && buf[1] == ':')
	{
	    taillen = 0;
	    buf += 2;
	    continue;
	}

	errno = 0;
	char *endp = 0;
	long word = strtol(buf, &endp, 16);
	if (!endp || endp == buf || endp - buf > 4 || (*endp && *endp != ':')
		|| errno == ERANGE || word < 0 || word > 0xffff) return -1;
	if (len >= explen) return -1;
	static const char valid[] = "0123456789abcdefABCDEF";
	while (buf != endp)
	{
	    // reject non-hexdigits
	    if (!strchr(valid, (unsigned char)*buf)) return -1;
	    ++buf;
	}
	if (taillen < 0)
	{
	    data[len++] = word >> 8;
	    data[len++] = word & 0xff;
	}
	else
	{
	    taildat[taillen++] = word >> 8;
	    taildat[taillen++] = word & 0xff;
	    len += 2;
	}
    }

    if (taillen >= 0)
    {
	if (len >= explen) return -1; // reject compressing nothing
	if (taillen > 0) memcpy(data + explen - taillen, taildat, taillen);
    }
    else if (len < explen) return -1; // reject missing parts
    return 0;
}

static void toString(PSC_IpAddr *self)
{
    int len = 0;
    if (self->proto == PSC_P_IPv4)
    {
	len = sprintf(self->str, "%hhu.%hhu.%hhu.%hhu",
		self->data[12], self->data[13],
		self->data[14], self->data[15]);
	if (len < 0) len = 0;
	if (self->prefixlen < 32) sprintf(self->str + len,
		"/%u", self->prefixlen);
    }
    else
    {
	unsigned word[8];
	struct { int pos; int len; } gaps[4] = {
	    {0, 0}, {0, 0}, {0, 0}, {0, 0} };
	int gapno = 0;
	int gap = 0;
	int gaplen = 0;
	for (int i = 0; i < 8; ++i)
	{
	    if (!(word[i] = (self->data[2*i] << 8) | self->data[2*i+1]))
	    {
		if (i > gaps[gapno].pos + gaps[gapno].len)
		{
		    if (gaps[gapno].len) ++gapno;
		    gaps[gapno].pos = i;
		    gaps[gapno].len = 1;
		}
		else ++gaps[gapno].len;
	    }
	}
	for (int i = 0; i <= gapno; ++i)
	{
	    if (gaps[i].len > gaplen)
	    {
		gap = gaps[i].pos;
		gaplen = gaps[i].len;
	    }
	}
	int needcolon = 0;
	for (int i = 0; i < 8;)
	{
	    if (i == gap && gaplen > 1)
	    {
		self->str[len++] = ':';
		self->str[len++] = ':';
		self->str[len] = 0;
		needcolon = 0;
		i += gaplen;
		continue;
	    }
	    if (needcolon) self->str[len++] = ':';
	    needcolon = 1;
	    int rc = sprintf(self->str + len, "%x", word[i]);
	    if (rc < 0) self->str[len] = 0;
	    else len += rc;
	    ++i;
	}
	if (self->prefixlen < 128) sprintf(self->str+len,
		"/%u", self->prefixlen);
    }
}

SOLOCAL PSC_IpAddr *PSC_IpAddr_fromSockAddr(const struct sockaddr *addr)
{
    uint8_t data[16] = {0};
    PSC_Proto proto = PSC_P_ANY;
    unsigned prefixlen = 0;
    int port = -1;
    const struct sockaddr_in *sain;
    const struct sockaddr_in6 *sain6;

    switch (addr->sa_family)
    {
	case AF_INET:
	    sain = (const struct sockaddr_in *)addr;
	    memcpy(data+12, &sain->sin_addr.s_addr, 4);
	    proto = PSC_P_IPv4;
	    prefixlen = 32;
	    port = sain->sin_port;
	    break;

	case AF_INET6:
	    sain6 = (const struct sockaddr_in6 *)addr;
	    memcpy(data, sain6->sin6_addr.s6_addr, 16);
	    proto = PSC_P_IPv6;
	    prefixlen = 128;
	    port = sain6->sin6_port;
	    break;

	default:
	    return 0;
    }

    PSC_IpAddr *self = PSC_malloc(sizeof *self);
#ifdef IPA_NO_ATOMICS
    if (pthread_mutex_init(&self->reflock, 0) != 0)
    {
	free(self);
	return 0;
    }
    self->refcnt = 1;
#else
    atomic_store_explicit(&self->refcnt, 1, memory_order_release);
#endif
    self->proto = proto;
    self->prefixlen = prefixlen;
    self->port = port;
    memcpy(self->data, data, 16);
    toString(self);

    return self;
}

SOEXPORT PSC_IpAddr *PSC_IpAddr_create(const char *str)
{
    uint8_t data[16] = { 0 };
    char buf[44];
    size_t inlen = strlen(str);
    if (inlen < 2 || inlen > 43) return 0;
    strcpy(buf, str);

    unsigned prefixlen = (unsigned)-1;
    char *prstr = strchr(buf, '/');
    if (prstr)
    {
	*prstr++ = 0;
	errno = 0;
	char *endp = 0;
	long prefixval = strtol(prstr, &endp, 10);
	if (!endp || endp == prstr || endp - prstr > 3
		|| *endp || errno == ERANGE
		|| prefixval < 0 || prefixval > 128) return 0;
	while (*prstr) if (!isdigit((unsigned char)*prstr++)) return 0;
	prefixlen = prefixval;
    }

    PSC_Proto proto = PSC_P_ANY;
    if (parsev4(data, buf) == 0)
    {
	if (prefixlen == (unsigned)-1) prefixlen = 32;
	else if (prefixlen > 32) return 0;
	proto = PSC_P_IPv4;
    }
    else if (parsev6(data, buf) == 0)
    {
	if (prefixlen == (unsigned)-1) prefixlen = 128;
	proto = PSC_P_IPv6;
    }
    else return 0;

    PSC_IpAddr *self = PSC_malloc(sizeof *self);
#ifdef IPA_NO_ATOMICS
    if (pthread_mutex_init(&self->reflock, 0) != 0)
    {
	free(self);
	return 0;
    }
    self->refcnt = 1;
#else
    atomic_store_explicit(&self->refcnt, 1, memory_order_release);
#endif
    self->proto = proto;
    self->prefixlen = prefixlen;
    self->port = -1;
    memcpy(self->data, data, 16);
    toString(self);

    return self;
}

SOEXPORT PSC_IpAddr *PSC_IpAddr_ref(const PSC_IpAddr *self)
{
    PSC_IpAddr *mut = (PSC_IpAddr *)self;
#ifdef IPA_NO_ATOMICS
    pthread_mutex_lock(&mut->reflock);
    ++mut->refcnt;
    pthread_mutex_unlock(&mut->reflock);
#else
    atomic_fetch_add_explicit(&mut->refcnt, 1, memory_order_acq_rel);
#endif
    return mut;
}

SOEXPORT PSC_IpAddr *PSC_IpAddr_tov4(const PSC_IpAddr *self,
	const PSC_IpAddr **prefixes)
{
    if (self->prefixlen < 96) return 0;

    int matches = 0;
    for (const PSC_IpAddr **prefix = prefixes; *prefix; ++prefix)
    {
	if (PSC_IpAddr_prefixlen(*prefix) == 96 &&
		PSC_IpAddr_matches(self, *prefix))
	{
	    matches = 1;
	    break;
	}
    }
    if (!matches) return 0;

    PSC_IpAddr *mapped = PSC_malloc(sizeof *mapped);
#ifdef IPA_NO_ATOMICS
    if (pthread_mutex_init(&mapped->reflock, 0) != 0)
    {
	free(mapped);
	return 0;
    }
    mapped->refcnt = 1;
#else
    atomic_store_explicit(&mapped->refcnt, 1, memory_order_release);
#endif
    mapped->proto = PSC_P_IPv4;
    mapped->prefixlen = self->prefixlen - 96;
    mapped->port = -1;
    memset(mapped->data, 0, 12);
    memcpy(mapped->data+12, self->data+12, 4);
    toString(mapped);

    return mapped;
}

SOEXPORT PSC_IpAddr *PSC_IpAddr_tov6(const PSC_IpAddr *self,
	const PSC_IpAddr *prefix)
{
    if (self->proto != PSC_P_IPv4 || prefix->prefixlen != 96) return 0;

    PSC_IpAddr *mapped = PSC_malloc(sizeof *mapped);
#ifdef IPA_NO_ATOMICS
    if (pthread_mutex_init(&mapped->reflock, 0) != 0)
    {
	free(mapped);
	return 0;
    }
    mapped->refcnt = 1;
#else
    atomic_store_explicit(&mapped->refcnt, 1, memory_order_release);
#endif
    mapped->proto = PSC_P_IPv6;
    mapped->prefixlen = self->prefixlen + 96;
    memcpy(mapped->data, prefix->data, 12);
    memcpy(mapped->data+12, self->data+12, 4);
    toString(mapped);

    return mapped;
}

SOEXPORT PSC_Proto PSC_IpAddr_proto(const PSC_IpAddr *self)
{
    return self->proto;
}

SOEXPORT unsigned PSC_IpAddr_prefixlen(const PSC_IpAddr *self)
{
    return self->prefixlen;
}

SOLOCAL int PSC_IpAddr_port(const PSC_IpAddr *self)
{
    return self->port;
}

SOLOCAL int PSC_IpAddr_sockAddr(const PSC_IpAddr *self,
	struct sockaddr *addr)
{
    if (self->proto == PSC_P_IPv4)
    {
	struct sockaddr_in *sain = (struct sockaddr_in *)addr;
	memset(sain, 0, sizeof *sain);
	sain->sin_family = AF_INET;
	memcpy(&sain->sin_addr.s_addr, self->data+12, 4);
	return 0;
    }
    if (self->proto == PSC_P_IPv6)
    {
	struct sockaddr_in6 *sain6 = (struct sockaddr_in6 *)addr;
	memset(sain6, 0, sizeof *sain6);
	sain6->sin6_family = AF_INET6;
	memcpy(sain6->sin6_addr.s6_addr, self->data, 16);
	return 0;
    }
    return -1;
}

SOEXPORT const void *PSC_IpAddr_raw(const PSC_IpAddr *self)
{
    switch (self->proto)
    {
	case PSC_P_IPv4:    return self->data + 12;
	default:	    return self->data;
    }
}

SOEXPORT const char *PSC_IpAddr_string(const PSC_IpAddr *self)
{
    return self->str;
}

SOEXPORT int PSC_IpAddr_equals(const PSC_IpAddr *self, const PSC_IpAddr *other)
{
    if (self->proto != other->proto) return 0;
    if (self->prefixlen != other->prefixlen) return 0;
    return !memcmp(self->data, other->data, 16);
}

SOEXPORT int PSC_IpAddr_matches(const PSC_IpAddr *self,
	const PSC_IpAddr *prefix)
{
    if (self->proto != prefix->proto) return 0;
    if (self->prefixlen < prefix->prefixlen) return 0;

    int dataOffset = self->proto == PSC_P_IPv4 ? 12 : 0;
    const uint8_t *addrData = self->data + dataOffset;
    const uint8_t *prefixData = prefix->data + dataOffset;

    unsigned bytes = prefix->prefixlen / 8;
    if (memcmp(addrData, prefixData, bytes)) return 0;
    unsigned bits = prefix->prefixlen % 8;
    if (!bits) return 1;
    uint8_t mask = (0xff << (8 - bits));
    return ((addrData[bytes] & mask) == (prefixData[bytes] & mask));
}

SOEXPORT void PSC_IpAddr_destroy(PSC_IpAddr *self)
{
    if (!self) return;
#ifdef IPA_NO_ATOMICS
    pthread_mutex_lock(&self->reflock);
    unsigned refcnt = --self->refcnt;
    pthread_mutex_unlock(&self->reflock);
    if (refcnt) return;
    pthread_mutex_destroy(&self->reflock);
#else
    if (atomic_fetch_sub_explicit(&self->refcnt, 1, memory_order_acq_rel) > 1)
    {
	return;
    }
#endif
    free(self);
}

