#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Testrun
{
    unsigned ntests;
    unsigned capacity;
    unsigned succeeded;
    unsigned failed;
    Testcase **tests;
};

struct Testcase
{
    char *name;
    testfunc func;
    const void *arg;
};

static void *xmalloc(size_t sz)
{
    void *p = malloc(sz);
    if (!p) abort();
    return p;
}

static void *xrealloc(void *p, size_t sz)
{
    void *np = realloc(p, sz);
    if (!np) abort();
    return np;
}

Testrun *Testrun_create(void)
{
    Testrun *self = xmalloc(sizeof *self);
    memset(self, 0, sizeof *self);
    return self;
}

void Testrun_add(Testrun *self, Testcase *test)
{
    if (self->ntests >= self->capacity)
    {
	self->capacity += 64;
	self->tests = xrealloc(self->tests,
		self->capacity * sizeof *self->tests);
    }
    self->tests[self->ntests++] = test;
}

void Testrun_addMany(Testrun *self, Testcase **cases)
{
    unsigned i = 0;
    Testcase *test = 0;
    while ((test = cases[i++])) Testrun_add(self, test);
    free(cases);
}

int Testrun_run(Testrun *self)
{
    for (unsigned i = 0; i < self->ntests; ++i)
    {
	Testcase *test = self->tests[i];
	printf("%s ... ", test->name);
	fflush(stdout);
	if (test->func(test->arg))
	{
	    puts("OK");
	    ++self->succeeded;
	}
	else
	{
	    printf("* %s ... FAILED\n", test->name);
	    ++self->failed;
	}
    }
    return !self->failed;
}

unsigned Testrun_total(const Testrun *self)
{
    return self->ntests;
}

unsigned Testrun_succeeded(const Testrun *self)
{
    return self->succeeded;
}

unsigned Testrun_failed(const Testrun *self)
{
    return self->failed;
}

void Testrun_destroy(Testrun *self)
{
    if (!self) return;
    for (unsigned i = 0; i < self->ntests; ++i)
    {
	Testcase_destroy(self->tests[i]);
    }
    free(self);
}

Testcase *Testcase_create(const char *name, testfunc func, const void *arg)
{
    Testcase *self = xmalloc(sizeof *self);
    size_t nmsz = strlen(name)+1;
    self->name = xmalloc(nmsz);
    memcpy(self->name, name, nmsz);
    self->func = func;
    self->arg = arg;
    return self;
}

Testcase **Testcase_createMany(const char *name, testfunc func,
	const void **arg)
{
    if (!arg) return 0;
    if (!*arg) return 0;

    unsigned n = 0;
    while (arg[n]) ++n;
    size_t namelen = strlen(name);
    int numlen = snprintf(0, 0, "%u", n-1);

    Testcase **cases = xmalloc((n+1) * sizeof cases);
    for (unsigned i = 0; i < n; ++i)
    {
	Testcase *tc = xmalloc(sizeof *tc);
	tc->name = xmalloc(namelen + numlen + 2);
	sprintf(tc->name, "%s_%0*u", name, numlen, i);
	tc->func = func;
	tc->arg = arg[i];
	cases[i] = tc;
    }
    cases[n] = 0;

    return cases;
}

void Testcase_destroy(Testcase *self)
{
    if (!self) return;
    free(self->name);
    free(self);
}

