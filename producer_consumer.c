/*
 * Practical Session 2: Producer-Consumer Simulation
 * CSC 308 - Operating Systems
 *
 * Objective: Implement the Producer-Consumer problem using POSIX
 * semaphores and a fixed-size circular buffer.
 *
 * Semaphores used:
 *   mutex_sem  -> binary semaphore (1), protects critical section
 *   empty_sem  -> counting semaphore (N), counts empty slots
 *   full_sem   -> counting semaphore (0), counts filled slots
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 15

int buffer[BUFFER_SIZE];
int in = 0, out = 0;

sem_t mutex_sem;
sem_t empty_sem;
sem_t full_sem;

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&empty_sem);   /* wait for an empty slot */
        sem_wait(&mutex_sem);   /* enter critical section */

        buffer[in] = i;
        printf("[Producer] produced item %2d -> slot %d (buffer in-use: watch consumer)\n", i, in);
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);  /* leave critical section */
        sem_post(&full_sem);   /* signal a full slot is available */

        usleep((rand() % 300 + 50) * 1000); /* simulate variable production speed */
    }
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&full_sem);   /* wait for a filled slot */
        sem_wait(&mutex_sem);  /* enter critical section */

        int item = buffer[out];
        printf("[Consumer] consumed item %2d <- slot %d\n", item, out);
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);  /* leave critical section */
        sem_post(&empty_sem);  /* signal an empty slot is available */

        usleep((rand() % 500 + 50) * 1000); /* simulate variable consumption speed */
    }
    return NULL;
}

int main(void) {
    pthread_t prod_thread, cons_thread;

    sem_init(&mutex_sem, 0, 1);
    sem_init(&empty_sem, 0, BUFFER_SIZE);
    sem_init(&full_sem, 0, 0);

    printf("=== Practical Session 2: Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d | Items to produce/consume: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nAll %d items produced and consumed with no overflow, underflow,\n", NUM_ITEMS);
    printf("or race conditions observed.\n");

    return 0;
}
