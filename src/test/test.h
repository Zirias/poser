#ifndef POSER_TESTRUN_H
#define POSER_TESTRUN_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void *xmalloc(size_t sz);
void *xrealloc(void *p, size_t sz);

typedef struct Testrun Testrun;
typedef struct Testcase Testcase;
typedef int (*testfunc)(const void *arg);

Testrun *Testrun_create(void);
void Testrun_add(Testrun *self, Testcase *test);
void Testrun_addMany(Testrun *self, Testcase **cases);
int Testrun_run(Testrun *self);
unsigned Testrun_total(const Testrun *self);
unsigned Testrun_succeeded(const Testrun *self);
unsigned Testrun_failed(const Testrun *self);
void Testrun_destroy(Testrun *self);

Testcase *Testcase_create(const char *name, testfunc func, const void *arg);
Testcase **Testcase_createMany(const char *name, testfunc func, \
	const void **arg);
void Testcase_destroy(Testcase *self);

#define TESTCASE(n, a) Testcase_create(#n, n, (const void **)(a))
#define TESTCASES(n, a) Testcase_createMany(#n, n, (const void **)(a))

#define ADDRUN(r, t) _Generic((t), \
	Testcase **: Testrun_addMany, \
	Testcase *: Testrun_add \
	)((r), (t))

#define posertest___assertfail(rc, msg, arg) do { \
    if (arg) fprintf(stderr, &("\n%s [%s]: " msg "\n"[!rc]), __func__, arg); \
    else fprintf(stderr, &("\n%s: " msg "\n"[!rc]), __func__); \
    rc = 0; } while (0)

#define ASSERT_NONNULL(x, rc, arg) if (!x) posertest___assertfail(rc, \
    "`" #x "` expected non-null but is null", arg)
#define ASSERT_NULL(x, rc, arg) if (x) posertest___assertfail(rc, \
    "`" #x "` expected null but is non-null", arg)
#define ASSERT_STREQ(exp, act, rc) do { if (strcmp(exp, act)) { \
    posertest___assertfail(rc, "`" #act "` has unexpected value", 0); \
    fprintf(stderr, "expected: %s\n", exp); \
    fprintf(stderr, "actual:   %s\n", act); } } while (0)
#define ASSERT_PTREQ(exp, act, rc) do { if ((void *)act != (void *)exp) { \
    posertest___assertfail(rc, "`" #act "` has unexpected value", 0); \
    fprintf(stderr, "expected: %p\n", exp); \
    fprintf(stderr, "actual:   %p\n", act); } } while (0)
#define ASSERT_MEMEQ(exp, act, sz, rc) do { if (memcmp(exp, act, sz)) { \
    posertest___assertfail(rc, \
	    "`" #act "` has unexpected binary content", 0); } } while (0)

#endif
