# BASH TOY SHELL #

A simple Bash-like shell written in C/POSIX to demonstrate process creation (`fork()`), program execution (`execvp()`), pipes, file descriptor manipulation, and command tokenization.

Developed as a personal project in early 2026. The project idea was taken from an undergraduate Operating Systems programming assignment.

## Features and Limitations ##

The shell supports:

1. Execution of external commands via `fork()` and `execvp()`.
2. Built-in commands: `cd` and `exit`.
3. Searching executables using the `PATH` environment variable.
4. A single pipe:
   ```bash
   command1 args... | command2 args...
   ```
5. Input (`<`) or output (`>`) redirection.
6. Either piping or redirection in a command, but **not both simultaneously**.
7. Background execution using the `&` symbol.
8. Displaying the current working directory as the shell prompt.

Current limitations:

- Maximum of one pipe per command.
- No support for multiple commands separated by `;`.
- No command history (up/down arrow keys are not implemented).
- No support for combining pipes with redirections.
- No job control (`fg`, `bg`, `jobs`, etc.).
- No wildcard expansion (`*`), variable expansion (`$VAR`), aliases, or command substitution.

## Interesting Facts ##

- The shell relies exclusively on POSIX system calls and standard C library functions.
- Pipe support is implemented using `pipe()`, `fork()`, `dup2()`, and `execvp()`.
- Redirection is implemented by manipulating file descriptors with `open()`, `dup2()`, and `close()`.
- Built-in commands (`cd` and `exit`) execute in the shell process itself instead of a child process.

## Caveats ##

The shell has been manually tested with numerous commands but has **not** been validated using an automated test suite. While it behaves similarly to a standard Bash shell for the supported features, unsupported syntax may produce undefined behavior or appropriate error messages.

* AI (Google's Gemini) was used as a programming assistant during development. It assisted with implementing a few utility functions (`print_pipeline()`, `trim_whitespace()`, and `handle_quotes()`), debugging and provided some interesting suggestions on the usage of signals (the implementation was taken from [here](https://beej.us/guide/bgnet/examples/server.c), an interesting stream socket server)

## How to Use ##

To compile, just type 
```bash
make
```
and to use, execute the resulting executable program as such:
```bash
./shell
```
To exit, either type *exit* or use *Ctrl+C*

### Example Test Commands

Basic execution

```bash
echo "hi"
echo a b c d
pwd
whoami
date
ls -la
```

Built-in commands

```bash
cd ..
pwd

cd /
pwd

cd .
exit
```

Background execution

```bash
sleep 5 &
echo done
```

Output redirection

```bash
echo hello > out.txt
cat out.txt

ls > listing.txt
cat listing.txt
```

Input redirection

```bash
cat < out.txt
wc -w < out.txt
```

Single pipe

```bash
ls | wc
echo hello | wc
cat out.txt | wc
ps | head
```

PATH lookup

```bash
ls
/bin/ls
/usr/bin/env
```