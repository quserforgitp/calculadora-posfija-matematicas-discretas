#include <stdio.h>
#include <stdlib.h>

// 1. [CONVERSION A POSTFIJA]
int main(int argc, char **argv)
{
    for (int i = 0; i < argc; i++)
    {
        if (i == 0)
            continue;
        printf("[%d] -> %s\n", i, argv[i]);
    }
    return EXIT_SUCCESS;
}