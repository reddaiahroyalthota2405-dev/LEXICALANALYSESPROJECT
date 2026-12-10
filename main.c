#include<stdio.h>
#include "lexer.h"

int main()
{
    char filename[100];

    printf("Enter the filename: ");

    if(scanf("%99s", filename) != 1) {
        printf("Error reading filename.\n");
        return 0;
    }

    lexical_analyzer(filename);

    return 0;
}