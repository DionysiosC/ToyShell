#include <stdio.h>

#include "shell.h"

char input[MAX_INPUT_SIZE];

int main(int argc, char **argv)
{
    struct pipeline p;
    printf("Max input line size:%d\n", MAX_INPUT_SIZE);

    init_signal_handler();
    while (1)
    {
        print_prompt();

        if (fgets(input, MAX_INPUT_SIZE, stdin) == NULL)
            break;

        if (parse_input(input, &p) == 0)
        {
            execute_pipeline(&p);
            free_pipeline(&p);
        }
    }

    return 0;
}
