#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_TOKENS 128
#define MAX_CMDS 32

// Split string by spaces
int tokenize(char *line, char **tokens) {
    int count = 0;
    char *p = strtok(line, " \n");
    while (p) {
        tokens[count++] = p;
        p = strtok(NULL, " \n");
    }
    tokens[count] = NULL;
    return count;
}

int main() {
    char line[1024];

    while (1) {
        printf("> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
            break;

        if (strcmp(line, "exit\n") == 0)
            break;

        char *tokens[MAX_TOKENS];
        int ntok = tokenize(line, tokens);
        if (ntok == 0)
            continue;

        int bg = 0;
        if (ntok > 0 && strcmp(tokens[ntok - 1], "&") == 0) {
            bg = 1;
            tokens[--ntok] = NULL;
        }

        // Split by '|'
        char *cmds[MAX_CMDS][MAX_TOKENS];
        int cmd_argc[MAX_CMDS];
        int cmd_count = 0;

        int start = 0;
        for (int i = 0; i <= ntok; i++) {
            if (i == ntok || strcmp(tokens[i], "|") == 0) {
                cmds[cmd_count][0] = NULL;
                int k = 0;
                for (int j = start; j < i; j++)
                    cmds[cmd_count][k++] = tokens[j];
                cmds[cmd_count][k] = NULL;
                cmd_argc[cmd_count] = k;
                cmd_count++;
                start = i + 1;
            }
        }

        int pipefds[2 * (cmd_count - 1)];
        for (int i = 0; i < cmd_count - 1; i++)
            pipe(pipefds + 2 * i);

        pid_t pids[MAX_CMDS];

        for (int i = 0; i < cmd_count; i++) {
            // Handle redirections only for first and last cmd
            int in_fd = -1, out_fd = -1;

            if (i == 0) {
                // input redirect
                for (int k = 0; k < cmd_argc[i]; k++) {
                    if (strcmp(cmds[i][k], "<") == 0) {
                        in_fd = open(cmds[i][k + 1], O_RDONLY);
                        cmds[i][k] = NULL;
                        break;
                    }
                }
            }

            if (i == cmd_count - 1) {
                for (int k = 0; k < cmd_argc[i]; k++) {
                    if (strcmp(cmds[i][k], ">") == 0) {
                        out_fd = open(cmds[i][k + 1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
                        cmds[i][k] = NULL;
                        break;
                    }
                    if (strcmp(cmds[i][k], ">>") == 0) {
                        out_fd = open(cmds[i][k + 1], O_WRONLY | O_CREAT | O_APPEND, 0666);
                        cmds[i][k] = NULL;
                        break;
                    }
                }
            }

            pids[i] = fork();
            if (pids[i] == 0) {
                // child
                if (i > 0) {
                    dup2(pipefds[2 * (i - 1)], 0);
                }
                if (i < cmd_count - 1) {
                    dup2(pipefds[2 * i + 1], 1);
                }

                if (in_fd != -1)
                    dup2(in_fd, 0);
                if (out_fd != -1)
                    dup2(out_fd, 1);

                for (int j = 0; j < 2 * (cmd_count - 1); j++)
                    close(pipefds[j]);

                execvp(cmds[i][0], cmds[i]);
                exit(1);
            }
        }

        for (int j = 0; j < 2 * (cmd_count - 1); j++)
            close(pipefds[j]);

        if (!bg) {
            for (int i = 0; i < cmd_count; i++)
                waitpid(pids[i], NULL, 0);
        } else {
            for (int i = 0; i < cmd_count; i++)
                waitpid(pids[i], NULL, WNOHANG);
        }
    }

    return 0;
}
