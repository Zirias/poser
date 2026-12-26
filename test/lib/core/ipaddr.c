#include "../../test.h"

#include <poser/core/ipaddr.h>

static const char *validv4[] = {
    "127.0.0.1",
    "192.168.255.1",
    "8.8.8.8",
    0
};

static int IpAddr_create_succeeds_with_valid_v4addr(const void *arg)
{
    (void)arg;
    int rc = 1;
    const char *str = arg;
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NONNULL(sut, rc, str);
    if (!rc) goto done;

    const char *tostr = PSC_IpAddr_string(sut);
    ASSERT_STREQ(str, tostr, rc);

done:
    PSC_IpAddr_destroy(sut);
    return rc;
}

static const char *validv6[] = {
    "fe80::1234:abcd",
    "fe80:1234:5678:90ab:cdef:1234:5678:90ab",
    "fe80:1:1:1:1:1:1:1",
    "fe80::1",
    "::1",
    0
};

static int IpAddr_create_succeeds_with_valid_v6addr(const void *arg)
{
    (void)arg;
    int rc = 1;
    const char *str = arg;
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NONNULL(sut, rc, str);
    if (!rc) goto done;

    const char *tostr = PSC_IpAddr_string(sut);
    ASSERT_STREQ(str, tostr, rc);

done:
    PSC_IpAddr_destroy(sut);
    return rc;
}

static const char *invalidv4[] = {
    "127.0.0.0001",
    "127.0.a.1",
    "10",
    "1.1.+1.1",
    "1.1.-1.1",
    "1.1..1",
    "1.256.1.1",
    "1.1.1.1.",
    0
};

static int IpAddr_create_fails_with_invalid_v4addr(const void *arg)
{
    (void)arg;
    int rc = 1;
    const char *str = arg;
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NULL(sut, rc, str);

    PSC_IpAddr_destroy(sut);
    return rc;
}

static const char *invalidv6[] = {
    "hello",
    "fe80",
    "fe80:0:0:0:0:0:1",
    "::1::1",
    "fe80::00001",
    "fe80:0:0:0:0:0:0:1:",
    "fe80:0:0:0:0:0:0:+1",
    0
};

static int IpAddr_create_fails_with_invalid_v6addr(const void *arg)
{
    (void)arg;
    int rc = 1;
    const char *str = arg;
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NULL(sut, rc, str);

    PSC_IpAddr_destroy(sut);
    return rc;
}

void Register_PSC_IpAddr_tests(Testrun *run)
{
    ADDRUN(run, TESTCASES(IpAddr_create_succeeds_with_valid_v4addr, validv4));
    ADDRUN(run, TESTCASES(IpAddr_create_succeeds_with_valid_v6addr, validv6));
    ADDRUN(run, TESTCASES(IpAddr_create_fails_with_invalid_v4addr, invalidv4));
    ADDRUN(run, TESTCASES(IpAddr_create_fails_with_invalid_v6addr, invalidv6));
}
