#include "test.h"

#include <stdio.h>
#include <stdlib.h>

void Register_PSC_IpAddr_tests(Testrun *run);
void Register_PSC_Queue_tests(Testrun *run);

int main(void)
{
    Testrun *run = Testrun_create();

    Register_PSC_IpAddr_tests(run);
    Register_PSC_Queue_tests(run);

    puts("\n******");
    puts("POSER testrunner started.");
    printf("Number of tests: %u\n", Testrun_total(run));
    puts("******\n");

    int rc = Testrun_run(run);

    puts("\n******");
    puts("POSER testrunner completed.");
    printf("Tests succeeded: %u\n", Testrun_succeeded(run));
    printf("Tests failed: %u\n", Testrun_failed(run));
    printf("Result: %s\n", rc ? "Success" : "FAILURE");
    puts("******\n");

    Testrun_destroy(run);
    return rc ? EXIT_SUCCESS : EXIT_FAILURE;
}
