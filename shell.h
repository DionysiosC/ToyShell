/*
 Simple bash terminal:
 - Supports max 1 pipe ($ command_1 arg_1 arg_2 ... | command_2 arg_1 arg_2 ...)
 - Supports either piping or input/output redirection, but not both simultaneously
 - Does not support multiple execution of commands seperated by ';'
 - Supports putting the command to background by using the '&' symbol
 - The POSIX.1 standard (_POSIX_C_SOURCE 200809L) is enabled, so we can use some signal flags etc.
 Designed to showcase the concept of pipes, the fork() function, the usage of file descriptors
 and tokenization in C.
*/
#ifndef SHELL
#define SHELL
#define _POSIX_C_SOURCE 200809L
#define MAX_INPUT_SIZE 256
#define MAX_CMDS 2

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

struct command
{
  int size;
  char *argv[256];
};

struct pipeline
{
  int num_commands;
  char infile[256], outfile[256];
  struct command commands[MAX_CMDS];
  short is_background; /* If the '&' character is present, do not wait for child process */
};

extern char current_dir[256];
extern struct pipeline p;

void init_signal_handler(void);
void print_prompt(void);
int  parse_input(char input[], struct pipeline *p);
int  execute_pipeline(struct pipeline *p);
void free_pipeline(struct pipeline *p);

static void sigchld_handler(int sig);
static void set_current_directory(void);
static void print_pipeline(struct pipeline *p);
static void trim_whitespace(char *in);
static void parse_pipeline(struct pipeline *p, char input[]);
static void parse_redirections(struct pipeline *p, char input[]);
static int  handle_quotes(char *token, char **saveptr);
static int  handle_redirection(struct pipeline *p);

#endif
