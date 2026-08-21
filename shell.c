#include "shell.h"

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>


char current_dir[MAX_INPUT_SIZE];

/* Signal handler to reap any zombie child processes */
void sigchld_handler(int sig)
{
    /* Wait for all dead child processes */
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
}

/*
Calls the signal handler to reap any leftover zombie processes
*/
void init_signal_handler()
{
    struct sigaction sa;

    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART|SA_NOCLDSTOP;

    if (sigaction(SIGCHLD, &sa, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
}

/* Updates the variable that holds the current path */
static void set_current_directory()
{
    getcwd(current_dir, MAX_INPUT_SIZE + 1);
}

/* Prints on the screen the current directory at every prompt */
void print_prompt()
{
    set_current_directory();
    printf("\033[32m%s$ ", current_dir); /* ANSI for green color */
}

/* Trim whitespace */
static void trim_whitespace(char *in)
{
    if (in == NULL)
        return;

    char *start = in;
    char *end;

    while (isspace((unsigned char)*start))
        start++;

    if (start != in)
        memmove(in, start, strlen(start) + 1);

    end = in + strlen(in);
    while (end > in && isspace((unsigned char)*(end - 1)))
        end--;

    *end = '\0';
}

/*
The input parser that handles first the user's input
- It also detects the existence of the '&' character
*/
int parse_input(char input[], struct pipeline *p)
{
    char* input_copy;
    char* token;

    /* --- Background execution detection --- */
    trim_whitespace(input);
    size_t len = strlen(input);
    if (!len)
        return -1;
    p->is_background = 0;
    while (len > 0)
    {
        if (input[len] == '&')
        {
            p->is_background = 1; /* If 1, we don't wait for the execution to finish */
            input[len] = '\0'; /* replace the & with the null terminator */
            break;
        }
        --len;
    }

    parse_pipeline(p,input);
    if (p->num_commands == 1)
    {
        parse_redirections(p,input);
    }
    else if (p->num_commands > 2)
    {
        puts("Cannot support more than one pipeline");
        return 0;
    }

    return 0;
}

/*
Special quote-handling function for the user's inputs arguements
*/
static int handle_quotes(char *token, char **saveptr)
{
    char quote_type = token[0];
    size_t len = strlen(token);

    memmove(token, token + 1, len);
    len--;

    while (len > 0 && token[len - 1] != quote_type)
    {
        char *next_word = strtok_r(NULL, " \t\n", saveptr);
        if (next_word == NULL)
        {
            break;
        }

        token[len] = ' ';
        token[len + 1] = '\0';
        len++;

        size_t next_len = strlen(next_word);
        strcat(token, next_word);
        len += next_len;
    }

    if (len > 0 && token[len - 1] == quote_type)
    {
        token[len - 1] = '\0';
    }

    return 0;
}

/*
The function that fills the pipeiline struct's fields
*/
static void parse_pipeline(struct pipeline *p, char input[])
{
    char *input_copy = strdup(input);
    p->num_commands = 0;

    int argc;
    char *token;
    char *save_pipe;
    char *save_arg;
    char *command = strtok_r(input_copy, "|", &save_pipe);

    while (command != NULL)
    {
        trim_whitespace(command);
        argc = 0;

        token = strtok_r(command, " \t\n", &save_arg);
        trim_whitespace(token);
        while (token != NULL)
        {
            if (token[0] == '\"' || token[0] == '\'')
                handle_quotes(token, &save_arg);
            p->commands[p->num_commands].argv[argc++] = strdup(token);
            token = strtok_r(NULL, " \t\n", &save_arg);
        }

        p->commands[p->num_commands].argv[argc] = NULL;
        p->commands[p->num_commands].size = argc;

        p->num_commands++;

        command = strtok_r(NULL, "|", &save_pipe);
    }
    free(input_copy);
}

/*
The function that fills the infile/outfile fields, used for io redirection
 */
static void parse_redirections(struct pipeline *p, char input[])
{
    if (p->num_commands > 1)
        return;

    char *copy = strdup(input);

    char *in = strchr(copy, '<');
    char *out = strchr(copy, '>');

    if (in) {
        *in = '\0';
        in++;

        if (out) {
            *out = '\0';   // terminate infile at >
        }

        trim_whitespace(in);
        strncpy(p->infile, in, 255);
        p->infile[255] = '\0';
    }

    if (out) {
        out++;

        trim_whitespace(out);
        strncpy(p->outfile, out, 255);
        p->outfile[255] = '\0';
    }
    free(copy);

    if (in || out)
    {
        for (int i=0; p->commands[0].argv[i] != NULL;i++){
            if (strcmp(p->commands[0].argv[i], "<") == 0 ||
                strcmp(p->commands[0].argv[i], ">") == 0)
            {
                p->commands[0].argv[i] = NULL;
                p->commands[0].size = i;
                break;
            }
        }
    }

}

/*
Handles the actual io redirection by manipulating the file descriptors of the process
*/
static int handle_redirection(struct pipeline *p)
{
    int fid_out, fid_in;

    if (p->outfile[0] != '\0')
    {
        fid_out = open(p->outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fid_out < 0)
        {
            perror("open output");
            return -1;
        }

        if (dup2(fid_out, STDOUT_FILENO) == -1)
        {
            perror("dup2");
            return -1;
        }
        close(fid_out);
    }

    if (p->infile[0] != '\0')
    {
        fid_in = open(p->infile, O_RDONLY);
        if (fid_in < 0)
        {
            perror("No Input File");
            return -1;
        }

        if (dup2(fid_in, STDIN_FILENO) == -1)
        {
            perror("dup2");
            return -1;
        }
        close(fid_in);
    }
    return 0;
}

/*
For Debugging
*/
static void print_pipeline(struct pipeline *p)
{
    printf("Pipeline:\n");
    printf("Number of commands: %d\n", p->num_commands);
    printf("Infile: %s\nOutfile: %s\n", p->infile, p->outfile);
    printf("Wait flag: %d\n\n", p->is_background);

    for (int i = 0; i < p->num_commands; i++)
    {
        struct command *cmd = &p->commands[i];

        printf("Command %d:\n", i);
        printf("  argc = %d\n", cmd->size);
        for (int j = 0; j < cmd->size; j++)
        {
            printf("  argv[%d] = \"%s\"\n", j, cmd->argv[j]);
        }

        printf("\n");
    }
}

/*
Calls the execvp() function to execute the command
- Also, uses the handle_redirection() function, in case of
    one command only.
*/
int execute_pipeline(struct pipeline *p)
{
    if (p->num_commands == 2)
    {
        int pfd[2];
        if (pipe(pfd) < 0)
        {
            perror("pipe");
            return -1;
        }

        pid_t pid1 = fork();

        if (pid1 == -1)
        {
            perror("fork");
            return -1;
        }

        if (pid1 == 0)   // First command
        {
            if (dup2(pfd[1], STDOUT_FILENO) == -1)
            {
                perror("dup2 error");
                return -1;
            }
            close(pfd[0]);
            close(pfd[1]);

            execvp(p->commands[0].argv[0],
                p->commands[0].argv);

            perror("execvp");
            return -1;
        }


        pid_t pid2 = fork();

        if (pid2 == -1)
        {
            perror("fork");
            return -1;
        }

        if (pid2 == 0)   // Second command
        {
            if (dup2(pfd[0], STDIN_FILENO) == -1)
            {
                perror("dup2 error");
                return -1;
            }
            close(pfd[0]);
            close(pfd[1]);

            execvp(p->commands[1].argv[0],
                p->commands[1].argv);

            perror("execvp");
            return -1;
        }

        close(pfd[0]);
        close(pfd[1]);

        if (!p->is_background)
        {
            waitpid(pid1, NULL, 0);
            waitpid(pid2, NULL, 0);
        }
    }
    else
    {
        /* Shell Built-in commands handling */
        if (strcmp(p->commands[0].argv[0], "cd") == 0)
        {
            if (p->commands[0].size == 1)
            {
                char *path = getenv("HOME");
                if (chdir(path) == -1)
                {
                    perror("cd");
                    return -1;
                }
            }
            else if (chdir(p->commands[0].argv[1]) == -1)
            {
                perror("cd");
                return -1;
            }
            return 0;
        }
        if (strcmp(p->commands[0].argv[0], "exit") == 0)
        {
            exit(0);
        }
        /* Can be augmented with handling for mkdir etc  */

        pid_t pid1 = fork();

        if (pid1 == -1)
        {
            perror("fork");
            return -1;
        }

        if (pid1 == 0)
        {
            handle_redirection(p);
            execvp(p->commands[0].argv[0],
                p->commands[0].argv);

            perror("execvp");
            return -1;
        }

        if (!p->is_background)
            waitpid(pid1, NULL, 0);
    }

    return 0;
}

/*
Necessary function to free the memory used by the pipeline struct
*/
void free_pipeline(struct pipeline *p)
{
    *p->infile = '\0';
    *p->outfile = '\0';
    for(int i=0;i<p->num_commands;i++)
    {
        for(int j=0;j<p->commands[i].size;j++)
        {
            free(p->commands[i].argv[j]);
        }
    }
}
