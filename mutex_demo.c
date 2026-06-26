/*
 * Practical Session 1: Mutex Lock Demonstration
 * CSC 308 - Operating Systems
 *
 * Objective: Demonstrate mutual exclusion using pthread mutex locks.
 * We run the SAME increment workload twice - once WITHOUT a mutex
 * (race condition) and once WITH a mutex (correct, mutually exclusive
 * access) - and compare the final counter value against the expected
 * value.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 1000000

long counter = 0;
pthread_mutex_t lock;

/* Each thread increments the shared counter WITHOUT protection */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        counter++; /* NOT atomic: read-modify-write race */
    }
    return NULL;
}

/* Each thread increments the shared counter WITH mutex protection */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void run_test(int use_mutex) {
    pthread_t threads[NUM_THREADS];
    counter = 0;

    if (use_mutex) {
        pthread_mutex_init(&lock, NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL,
                        use_mutex ? increment_with_mutex : increment_without_mutex,
                        NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    if (use_mutex) {
        pthread_mutex_destroy(&lock);
    }

    long expected = (long)NUM_THREADS * INCREMENTS_PER_THREAD;
    printf("%-7s mutex -> Counter: %-10ld Expected: %-10ld %s\n",
           use_mutex ? "WITH" : "WITHOUT",
           counter, expected,
           (counter == expected) ? "CORRECT" : "INCORRECT (race condition)");
}

int main(void) {
    printf("=== Practical Session 1: Mutex Lock Demonstration ===\n");
    printf("Threads: %d | Increments per thread: %d\n\n", NUM_THREADS, INCREMENTS_PER_THREAD);

    printf("Running WITHOUT mutex (race condition expected):\n");
    run_test(0);

    printf("\nRunning WITH mutex (mutual exclusion enforced):\n");
    run_test(1);

    printf("\nTip: run this program multiple times. The WITHOUT-mutex result\n");
    printf("will vary (non-deterministic); the WITH-mutex result will always\n");
    printf("match the expected value.\n");

    return 0;
}
