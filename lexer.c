#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<stddef.h>
#include<ctype.h>
#include "lexer.h"

#define SIZE 256

/* C language keywords */
const char *keywords[] =
{
    "auto", "break", "case", "char", "const", "continue",
    "default", "do", "double", "else", "enum", "extern",
    "float", "for", "goto", "if", "inline", "int",
    "long", "register", "restrict", "return", "short",
    "signed", "sizeof", "static", "struct", "switch",
    "typedef", "union", "unsigned", "void", "volatile",
    "while", "_Alignas", "_Alignof", "_Atomic",
    "_Bool", "_Complex", "_Generic", "_Imaginary",
    "_Noreturn", "_Static_assert", "_Thread_local"
};

#define KEYWORD_COUNT (sizeof(keywords) / sizeof(keywords[0]))

int is_keyword(const char *word) {
    for(size_t i=0; i<KEYWORD_COUNT; i++){
        if(strcmp(word, keywords[i]) == 0) {
            return 1; // It's a keyword
        }
    }

    return 0; // Not a keyword
}


// display a tokens

void print_token(const char *type, const char *value) {
    printf("%-20s : %s\n", type, value);
}

// add a character to safely token buffer 

void add_char(char *token, int *index, int ch) {
    if(*index < SIZE - 1) {
        token[(*index)++] = (char)ch;
    }
}

//read a identifier or keyword from the file

void scan_identifier(FILE *fp, int first)
{
    char token[SIZE] = {0};
    int index = 0;
    int ch;

    add_char(token, &index, first);

    while((ch = fgetc(fp)) != EOF) 
    {
        if(isalnum(ch) || ch == '_')
        {
            add_char(token, &index, ch);
        } 
        else 
        {
            ungetc(ch, fp);
            break;
        }
    }

    token[index] = '\0';

    if(is_keyword(token)) {
        print_token("Keyword", token);
    } else {
        print_token("Identifier", token);
    }
}

// read integer or floating point constants from the file

void scan_number(FILE *fp, int first)
{
    char token[SIZE] = {0};
    int index = 0;
    int ch;
    int is_float = 0;
    int previous = first;

    add_char(token, &index, first);

    if(first == '.') {
        is_float = 1;
    }

    while((ch = fgetc(fp)) != EOF)
    {
        if(isalnum(ch) || ch == '.')
        {
            if(ch == '.' || ch == 'e' || ch == 'E' ||ch == 'p' || ch == 'P' ) {
                is_float = 1;
            }
            add_char(token, &index, ch);
            previous = ch;
        }
        else if((ch == '+' || ch == '-') && (previous == 'e' || previous == 'E' || previous == 'p' || previous == 'P')) {
            add_char(token, &index, ch);
            previous = ch;
        }
        else
        {
            ungetc(ch, fp);
            break;
        }
    }

    token[index] = '\0';

    if(is_float) {
        print_token("FLOAT CONSTANT", token);
    }
    else {
        print_token("INTEGER CONSTANT", token);
    }
}

//Read string and character constants 

void scan_quoted(FILE *fp, int quote)
{
    char token[SIZE] = {0};
    int index = 0;
    int ch;
    int closed = 0;

    add_char(token, &index, quote);

    while((ch = fgetc(fp)) != EOF)
    {
        add_char(token, &index, ch);
        if(ch == '\\')
        {
            ch = fgetc(fp);
            if(ch == EOF) {
                break;
            }
            add_char(token, &index, ch);
        }
        else if(ch == quote)
        {
            closed = 1;
            break;
        }
        else if(ch == '\n')
        {
            break;
        }
    }

    token[index] = '\0';

    if(!closed) {
        print_token("INVALID LITERAL", token);
    }
    else if(quote == '"') {
        print_token("STRING CONSTANT", token);
    }
    else {
        print_token("CHARACTER CONSTANT", token);
    }
}


// Skip single line comments 

void skip_single_comment(FILE *fp)
{
    int ch;
    while((ch = fgetc(fp)) != EOF && ch != '\n')
    {
        ;
    }

    print_token("COMMENT", "Single-line comment");
}

// Skip multi-line comments 

void skip_multi_comment(FILE *fp)
{
    int ch;
    int previous = 0;
    int closed = 0;

    while((ch = fgetc(fp)) != EOF)
    {
        if(previous == '*' && ch == '/') {
            closed = 1;
            break;
        }

        previous = ch;
    }

    if(closed) {
        print_token("COMMENT", "Multi-line comment");
    }
    else
    {
        print_token("INVALID COMMENT", "Unterminated comment");
    }
}

/* Recognize operators */

void scan_operator(FILE *fp, int first)
{
    static const char *operators[] = 
    {
        "++", "--", "->", "<<", ">>",
        "<=", ">=", "==", "!=", "&&", "||",
        "+=", "-=", "*=", "/=", "%=",
        "&=", "|=", "^=", "<<=", ">>=",
        "...", "##",
        "+", "-", "*", "/", "%",
        "=", "<", ">", "!", "&", "|",
        "^", "~", "?", ":", "#", ".",
        "(", ")", "[", "]", "{", "}",
        ";", ","
    };

    char candidate[4] = {0};
    int second = fgetc(fp);
    int third = EOF;

    candidate[0] = (char)first;

    if(second != EOF)
    {
        candidate[1] = (char)second;

        if(first == '<' || first == '>' || first == '.' || first == '#')
        {
            third = fgetc(fp);

            if(third != EOF)
            {
                candidate[2] = (char)third;
            }
        }
    }
        candidate[3] = '\0';
        int count = sizeof(operators) / sizeof(operators[0]);

        /*try matching three character operators frist*/

        if (strlen(candidate) == 3)
        {
            for(int i=0; i<count; i++)
            {
                if(strcmp(candidate, operators[i]) == 0)
                {
                    print_token("OPERATOR/SYMBOL", candidate);
                    return;
                }
            }
        }

        /* try matching two-character operators */

        if(candidate[1] != '\0')
        {
            candidate[2] = '\0';

            for(int i=0;i<count; i++)
            {
                if(strcmp(candidate, operators[i]) == 0)
                {
                    if(third != EOF) 
                    {
                        ungetc(third, fp);
                    }
                    print_token("OPERATOR/SYMBOL", candidate);
                    return;
                }
            }
        }

        /* try matching single-character operators or symbols */

        candidate[1] = '\0';

        for(int i=0; i<count; i++)
        {
            if(strcmp(candidate, operators[i]) == 0)
            {
                if (third != EOF)
                {
                    ungetc(third, fp);
                }

                if(second != EOF)
                {
                    ungetc(second, fp);
                }
                print_token("OPERATOR/SYMBOL", candidate);
                return;
            }
        }
        
        if(third != EOF)
        {
            ungetc(third, fp);
        }
        if(second != EOF)
        {
            ungetc(second, fp);
        }

        print_token("UNKNOWN", candidate);
}

/* Main lexical analyzer function */

void lexical_analyzer(const char *filename)
{
    FILE *fp = fopen(filename, "r");

    if(fp == NULL)
    {
        printf("Error: Unable to open file %s\n", filename);
        return;
    }

    int ch;

    printf("\n---------------------------------------\n");
    printf("            LEXICAL ANALYZER\n");
    printf("---------------------------------------\n\n");

    while((ch = fgetc(fp)) != EOF)
    {
        /* Ignore whitespace*/ 

        if(isspace((unsigned char)ch))
        {
            continue;
        }

        /* identifier or keyword */ 

        if(isalpha((unsigned char)ch) || ch == '_')
        {
            scan_identifier(fp, ch);
        }

        /* Integer or floating-point constant */

        else if(isdigit((unsigned char)ch))
        {
            scan_number(fp, ch);
        }

        /* Floating-point constant starting with dot */

        else if(ch == '.')
        {
            int next = fgetc(fp);
            if(next != EOF && isdigit((unsigned char)next))
            {
                ungetc(next, fp);
                scan_number(fp, ch);
            }
            else
            {
                if(next != EOF)
                {
                    ungetc(next, fp);
                }
                scan_operator(fp, ch);
            }
        }

        /* string literal */

        else if(ch == '"')
        {
            scan_quoted(fp, ch);
        }

        else if(ch == '\'')
        {
            scan_quoted(fp, ch);
        }

        /* comments or division operator */

        else if(ch == '/')
        {
            int next = fgetc(fp);

            if(next == '/')
            {
                skip_single_comment(fp);
            }
            else if(next == '*')
            {
                skip_multi_comment(fp);
            }
            else
            {
                if(next != EOF)
                {
                    ungetc(next, fp);
                }
                scan_operator(fp, ch);
            }
        }

        /* operator or symbol */

        else
        {
            scan_operator(fp, ch);
        }
    }

    fclose(fp);

    printf("\n---------------------------------------\n");
    printf("           ANALYSIS COMPLETED\n");
    printf("---------------------------------------\n");
}


