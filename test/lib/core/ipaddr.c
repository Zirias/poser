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
    "1::",
    "::",
    0
};

static int IpAddr_create_succeeds_with_valid_v6addr(const void *arg)
{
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
    " 1.1.1.1",
    "1.1.1.1 ",
    0
};

static int IpAddr_create_fails_with_invalid_v4addr(const void *arg)
{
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
    "fex0::1",
    "fe80:0:0:0:0:0:1",
    "::1::1",
    "fe80::00001",
    "fe80:0:0:0:0:0:0:1:",
    "fe80:0:0:0:0:0:0:+1",
    "1:2:3:4::5:6:7:8",
    "fe80:ffff:1.1.1.1",
    "fe80:1.1.1.1::1",
    0
};

static int IpAddr_create_fails_with_invalid_v6addr(const void *arg)
{
    int rc = 1;
    const char *str = arg;
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NULL(sut, rc, str);

    PSC_IpAddr_destroy(sut);
    return rc;
}

typedef const char *const strlist[];
static const char *const *noncanon[] = {
    (strlist){ "127.000.000.001", "127.0.0.1" },
    (strlist){ "fe80::1:0:0:0:0:1", "fe80:0:1::1" },
    (strlist){ "fe80:0:0:1:1::1", "fe80::1:1:0:0:1" },
    (strlist){ "::0001", "::1" },
    (strlist){ "fe80:ffff:0:0:0:0:0:1", "fe80:ffff::1" },
    (strlist){ "fe80:ffff::1.1.1.1", "fe80:ffff::101:101" },
    (strlist){ "1:2:3:4:5:6:1.2.3.4", "1:2:3:4:5:6:102:304" },
    (strlist){ "::FFFF", "::ffff" },
    (strlist){ "fe80:ffff:1:2::a:b:c", "fe80:ffff:1:2:0:a:b:c" },
    0
};

static int IpAddr_create_from_noncanon_canonicalizes(const void *arg)
{
    int rc = 1;
    const char *const *nc = arg;
    const char *str = nc[0];
    const char *expected = nc[1];
    PSC_IpAddr *sut = PSC_IpAddr_create(str);

    ASSERT_NONNULL(sut, rc, str);
    if (!rc) goto done;

    const char *tostr = PSC_IpAddr_string(sut);
    ASSERT_STREQ(expected, tostr, rc);

done:
    PSC_IpAddr_destroy(sut);
    return rc;
}

void Register_PSC_IpAddr_tests(Testrun *run)
{
    ADDRUN(run, TESTCASES(IpAddr_create_succeeds_with_valid_v4addr, validv4));
    ADDRUN(run, TESTCASES(IpAddr_create_succeeds_with_valid_v6addr, validv6));
    ADDRUN(run, TESTCASES(IpAddr_create_fails_with_invalid_v4addr, invalidv4));
    ADDRUN(run, TESTCASES(IpAddr_create_fails_with_invalid_v6addr, invalidv6));
    ADDRUN(run, TESTCASES(IpAddr_create_from_noncanon_canonicalizes, noncanon));
}
