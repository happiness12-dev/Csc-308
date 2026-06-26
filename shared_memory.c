/*
 * Practical Session 4: Shared Memory Programming
 * CSC 308 - Operating Systems
 *
 * Objective: Implement inter-process communication using shared
 * memory between a parent and child process, synchronized with
 * POSIX unnamed semaphores placed inside the shared segment
 * (pshared = 1 so they work across process boundaries).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>

#define DATA_SIZE 1024

typedef struct {
    sem_t writer_turn; /* signals it's the writer's (child's) turn */
    sem_t reader_turn; /* signals it's the reader's (parent's) turn */
    char data[DATA_SIZE];
} shared_data_t;

int main(void) {
    /* 1. Create a shared memory segment with shmget() */
    int shmid = shmget(IPC_PRIVATE, sizeof(shared_data_t), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget failed");
        exit(1);
    }
    printf("[Setup] Shared memory segment created (id: %d, size: %zu bytes)\n",
           shmid, sizeof(shared_data_t));

    /* 2. Attach the segment with shmat() (this happens in BOTH
     *    parent and child since fork() copies the attached pointer) */
    shared_data_t *shm = (shared_data_t *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) {
        perror("shmat failed");
        exit(1);
    }

    /* Semaphores live INSIDE shared memory, so they must be
     * process-shared (pshared = 1) to synchronize parent and child */
    sem_init(&shm->writer_turn, 1, 1);
    sem_init(&shm->reader_turn, 1, 0);

    /* Flush stdout BEFORE fork(). Otherwise the unflushed buffer
     * containing the "[Setup]" line gets duplicated into the child's
     * copy of the process and printed twice. */
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        exit(1);
    }

    if (pid == 0) {
        /* --- Child process: WRITER --- */
        sem_wait(&shm->writer_turn);

        /* 3. Write data from one process */
        strcpy(shm->data, "Hello from child process via shared memory!");
        printf("[Child]  Wrote data to shared memory.\n");

        sem_post(&shm->reader_turn);

        /* 5. Clean up this process's attachment with shmdt() */
        shmdt(shm);
        exit(0);
    } else {
        /* --- Parent process: READER --- */
        sem_wait(&shm->reader_turn);

        /* 3. Read data from another process */
        printf("[Parent] Read data: \"%s\"\n", shm->data);

        wait(NULL); /* wait for child to finish */

        sem_destroy(&shm->writer_turn);
        sem_destroy(&shm->reader_turn);

        /* 5. Clean up: detach, then remove the segment with
         *    shmctl(IPC_RMID) so it doesn't linger on the system */
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        printf("[Parent] Shared memory segment detached and removed.\n");
    }

    return 0;
}
