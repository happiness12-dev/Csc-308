/*
 * Practical Session 3: Semaphore Implementation in C
 * CSC 308 - Operating Systems
 *
 * Objective: Compare mutex locks and semaphores for protecting a
 * shared resource, then experiment with a counting semaphore that
 * allows several threads to access a resource pool simultaneously.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_THREADS 5
#define INCREMENTS 200000
#define POOL_SIZE 3   /* counting semaphore: allow 3 threads simultaneously */

long counter = 0;
sem_t binary_sem;
pthread_mutex_t mutex_lock;
sem_t pool_sem;

/* --- Part A: binary semaphore used like a mutex --- */
void *increment_with_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        sem_wait(&binary_sem);
        counter++;
        sem_post(&binary_sem);
    }
    return NULL;
}

/* --- Part A: pthread mutex, for comparison --- */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&mutex_lock);
        counter++;
        pthread_mutex_unlock(&mutex_lock);
    }
    return NULL;
}

/* --- Part B: counting semaphore as a resource pool --- */
void *use_resource_pool(void *arg) {
    int id = *(int *)arg;
    sem_wait(&pool_sem);
    printf("Thread %d acquired a resource slot.\n", id);
    sleep(1); /* simulate using the resource (e.g. DB connection) */
    printf("Thread %d releasing its resource slot.\n", id);
    sem_post(&pool_sem);
    return NULL;
}

double run_threads(void *(*func)(void *)) {
    pthread_t threads[NUM_THREADS];
    counter = 0;
    clock_t start = clock();

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, func, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_t end = clock();
    return (double)(end - start) / CLOCKS_PER_SEC;
}

int main(void) {
    printf("=== Practical Session 3: Semaphore vs Mutex Comparison ===\n\n");

    sem_init(&binary_sem, 0, 1);
    double sem_time = run_threads(increment_with_semaphore);
    printf("Semaphore -> Counter: %-9ld CPU time: %.4fs\n", counter, sem_time);
    sem_destroy(&binary_sem);

    pthread_mutex_init(&mutex_lock, NULL);
    double mutex_time = run_threads(increment_with_mutex);
    printf("Mutex     -> Counter: %-9ld CPU time: %.4fs\n", counter, mutex_time);
    pthread_mutex_destroy(&mutex_lock);

    printf("\nBoth give the correct result (%d). Mutexes are typically\n", NUM_THREADS * INCREMENTS);
    printf("slightly faster for simple binary exclusion since they are\n");
    printf("simpler constructs; semaphores generalize to counting.\n");

    printf("\n=== Counting Semaphore Demo: Resource Pool of %d ===\n", POOL_SIZE);
    sem_init(&pool_sem, 0, POOL_SIZE);

    pthread_t pool_threads[NUM_THREADS];
    int ids[NUM_THREADS];
    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i + 1;
        pthread_create(&pool_threads[i], NULL, use_resource_pool, &ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(pool_threads[i], NULL);
    }
    sem_destroy(&pool_sem);

    printf("\nNotice that only %d threads ever held the resource at once,\n", POOL_SIZE);
    printf("even though %d threads requested it.\n", NUM_THREADS);

    return 0;
}
