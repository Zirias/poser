#include "../../test.h"

#include <limits.h>
#include <poser/core/queue.h>
#include <poser/core/random.h>

#define TESTITEMSZ 256

static const char *nitems[] = {
    "5",
    "10",
    "20",
    "40",
    "80",
    "160",
    0
};

static int Queue_dequeue_delivers_enqueued_items_correctly(const void *arg)
{
    int rc = 1;
    const char *str = arg;
    PSC_Queue *sut = 0;
    char **testset = 0;

    char *endp;
    long ln = strtol(str, &endp, 10);
    if (!endp || endp == str || *endp || ln < 1 || ln > UINT_MAX)
    {
	fprintf(stderr, "*** [ERROR] %s: preparation failed!\n", __func__);
	abort();
    }

    unsigned n = (unsigned)ln;
    unsigned i = 0;

    testset = xmalloc(n * sizeof *testset);

    for (i = 0; i < n; ++i)
    {
	testset[i] = xmalloc(TESTITEMSZ);
	PSC_Random_bytes(testset[i], TESTITEMSZ, PSC_RF_NONBLOCK);
    }

    sut = PSC_Queue_create();
    ASSERT_NONNULL(sut, rc, str);
    if (!rc) goto done;
    for (i = 0; i < n; ++i)
    {
	char *item = xmalloc(TESTITEMSZ);
	memcpy(item, testset[i], TESTITEMSZ);
	PSC_Queue_enqueue(sut, item, free);
    }

    for (i = 0; i < n; ++i)
    {
	char *item = PSC_Queue_dequeue(sut);

	ASSERT_NONNULL(item, rc, str);
	if (!rc) goto done;

	ASSERT_MEMEQ(testset[i], item, TESTITEMSZ, rc);
	if (!rc) goto done;
    }

done:
    PSC_Queue_destroy(sut);
    for (i = 0; i < n; ++i) free(testset[i]);
    free(testset);
    return rc;
}


#define REG(f, a) ADDRUN(run, TESTCASES(f, a))
void Register_PSC_Queue_tests(Testrun *run)
{
    REG(Queue_dequeue_delivers_enqueued_items_correctly, nitems);
}
