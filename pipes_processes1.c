// C program: two-way communication between parent and child using two pipes
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <string.h>
#include <sys/wait.h>

#define BUF 256

int main(void) {
    int p1_to_p2[2]; // parent -> child
    int p2_to_p1[2]; // child  -> parent

    char suffix_child[] = "howard.edu";
    char input1[BUF] = {0};
    pid_t pid;

    if (pipe(p1_to_p2) == -1) { perror("pipe p1_to_p2"); return 1; }
    if (pipe(p2_to_p1) == -1) { perror("pipe p2_to_p1"); return 1; }

    printf("Other string is: %s\n", suffix_child);
    printf("Input : ");
    fflush(stdout);

    if (scanf("%255s", input1) != 1) {
        fprintf(stderr, "Failed to read first input\n");
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid > 0) {
        /* ---------------- Parent (P1) ---------------- */
        // close unused ends
        close(p1_to_p2[0]); // parent won't read from A
        close(p2_to_p1[1]); // parent won't write to B

        // send first input to child
        write(p1_to_p2[1], input1, strlen(input1) + 1);
        close(p1_to_p2[1]); // done writing A

        // read second input from child
        char input2[BUF] = {0};
        ssize_t r = read(p2_to_p1[0], input2, sizeof(input2));
        if (r <= 0) {
            perror("read from child");
            // still wait for child to avoid zombie
            wait(NULL);
            close(p2_to_p1[0]);
            return 1;
        }
        close(p2_to_p1[0]);

        // build: first_input + "howard.edu" + second_input
        char out1[BUF * 2] = {0};
        char final[BUF * 3] = {0};
        snprintf(out1, sizeof(out1), "%s%s", input1, suffix_child);
        snprintf(final, sizeof(final), "%s%s", out1, input2);

        // Child already printed out1. Parent prints the final combined line.
        printf("Output : %s\n", final);
        fflush(stdout);

        wait(NULL);
        return 0;
    } else {
        /* ---------------- Child (P2) ---------------- */
        // close unused ends
        close(p1_to_p2[1]); // child won't write to A
        close(p2_to_p1[0]); // child won't read from B

        // read first input from parent
        char recv1[BUF] = {0};
        ssize_t r = read(p1_to_p2[0], recv1, sizeof(recv1));
        if (r <= 0) {
            perror("read from parent");
            close(p1_to_p2[0]);
            close(p2_to_p1[1]);
            _exit(1);
        }
        close(p1_to_p2[0]);

        // concatenate "howard.edu" and print
        char out1[BUF * 2] = {0};
        snprintf(out1, sizeof(out1), "%s%s", recv1, suffix_child);
        printf("Output : %s\n", out1);
        fflush(stdout);

        // prompt for second input and send to parent
        char input2[BUF] = {0};
        printf("Input : ");
        fflush(stdout);
        if (scanf("%255s", input2) != 1) {
            fprintf(stderr, "Failed to read second input\n");
            close(p2_to_p1[1]);
            _exit(1);
        }

        write(p2_to_p1[1], input2, strlen(input2) + 1);
        close(p2_to_p1[1]);

        _exit(0);
    }
}
