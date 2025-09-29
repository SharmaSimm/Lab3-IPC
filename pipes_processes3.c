#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <grep-pattern>\n", argv[0]);
        return 1;
    }

    int pipe1[2]; // cat -> grep
    int pipe2[2]; // grep -> sort
    pid_t pid_grep, pid_sort;

    if (pipe(pipe1) == -1) { perror("pipe1"); return 1; }
    if (pipe(pipe2) == -1) { perror("pipe2"); return 1; }

    /* ---------- fork grep (P2) ---------- */
    pid_grep = fork();
    if (pid_grep < 0) { perror("fork grep"); return 1; }

    if (pid_grep == 0) {
        // child: exec grep <pattern>
        // stdin  <- pipe1[0]
        // stdout -> pipe2[1]

        if (dup2(pipe1[0], STDIN_FILENO) == -1) { perror("dup2 grep stdin"); _exit(1); }
        if (dup2(pipe2[1], STDOUT_FILENO) == -1) { perror("dup2 grep stdout"); _exit(1); }

        // close all pipe fds (already duplicated)
        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);

        char *grep_args[] = {"grep", argv[1], NULL};
        execvp("grep", grep_args);
        perror("execvp grep");
        _exit(1);
    }

    /* ---------- fork sort (P3) ---------- */
    pid_sort = fork();
    if (pid_sort < 0) { perror("fork sort"); return 1; }

    if (pid_sort == 0) {
        // grandchild: exec sort
        // stdin <- pipe2[0]

        if (dup2(pipe2[0], STDIN_FILENO) == -1) { perror("dup2 sort stdin"); _exit(1); }

        // close all pipe fds
        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);

        char *sort_args[] = {"sort", NULL};
        execvp("sort", sort_args);
        perror("execvp sort");
        _exit(1);
    }

    /* ---------- parent: exec cat scores (P1) ---------- */
    // stdout -> pipe1[1]
    if (dup2(pipe1[1], STDOUT_FILENO) == -1) { perror("dup2 cat stdout"); return 1; }

    // parent doesn't need any pipe read ends; close everything
    close(pipe1[0]); close(pipe1[1]);
    close(pipe2[0]); close(pipe2[1]);

    char *cat_args[] = {"cat", "scores", NULL};
    execvp("cat", cat_args);
    perror("execvp cat");
    return 1;
}






