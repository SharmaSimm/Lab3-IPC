// shm_psdd.c
// Parent/Child via System V shared memory using strict alternation (Tanenbaum).
// BankAccount and Turn are shared ints. Dad deposits, Student withdraws.

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>

#define LOOPS 25

/* inclusive random in [a,b] */
static int rand_between(int a, int b) {
    if (b < a) { int t = a; a = b; b = t; }
    return a + (rand() % (b - a + 1));
}

int main(void) {
    int shmid;
    volatile int *shm = NULL;      // base address
    volatile int *BankAccount;     // shm[0]
    volatile int *Turn;            // shm[1]
    pid_t pid;

    // create shared segment for 2 ints
    shmid = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); return 1; }

    shm = (volatile int *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) { perror("shmat"); return 1; }

    BankAccount = &shm[0];
    Turn        = &shm[1];

    *BankAccount = 0;   // dollars
    *Turn        = 0;   // 0 = Dad’s turn, 1 = Student’s turn

    pid = fork();
    if (pid < 0) {
        perror("fork");
        shmdt((const void *)shm);
        shmctl(shmid, IPC_RMID, NULL);
        return 1;
    }

    if (pid == 0) {
        /* ---------------- Child: Poor Student ---------------- */
        srand((unsigned)time(NULL) ^ (unsigned)getpid());

        for (int i = 0; i < LOOPS; i++) {
            sleep(rand_between(0, 5));                 // random delay 0..5s

            int account = *BankAccount;                // local copy

            while (*Turn != 1) {
                // strict alternation no-op (busy wait)
            }

            int balance = rand_between(0, 50);         // student needs 0..50
            printf("Poor Student needs $%d\n", balance);

            if (balance <= account) {
                account -= balance;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }

            *BankAccount = account;                    // write back
            *Turn = 0;                                 // Dad’s turn
            fflush(stdout);
        }

        shmdt((const void *)shm);
        _exit(0);
    }

    /* ---------------- Parent: Dear Old Dad ---------------- */
    srand((unsigned)time(NULL) ^ (unsigned)getpid());

    for (int i = 0; i < LOOPS; i++) {
        sleep(rand_between(0, 5));                     // random delay 0..5s

        int account = *BankAccount;                    // local copy

        while (*Turn != 0) {
            // strict alternation no-op
        }

        if (account <= 100) {
            int balance = rand_between(0, 100);        // Dad "has" 0..100
            if ((balance % 2) == 0) {
                account += balance;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        } else {
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
        }

        *BankAccount = account;                        // write back
        *Turn = 1;                                     // Student’s turn
        fflush(stdout);
    }

    // wait for child, show final, clean up
    wait(NULL);
    printf("Final Balance = $%d\n", *BankAccount);

    shmdt((const void *)shm);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}

