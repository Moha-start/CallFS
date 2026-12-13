#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>
#include <stdbool.h>
#include "str.h"
#include "CLI.h"

uint sizeword(char * phrase,int ind){
    uint size=0;
    if(phrase[0]=='/'&&phrase[1]=='/') return size;
    for (;ind>=0 &&is_char(phrase[ind]);ind--,size++);
    return size;
}

bool is_char(char c){
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')||c=='_'||(c>='0'&&c<='9')) {
        return true;
    }
    return false;
}

bool existe(char ** list,char * word,uint last){
    static char *c_tokens[] = {
        // --- C Keywords (C89 / C99 / C11 / C23) ---
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "double", "else", "enum", "extern", "float", "for", "goto", "if",
        "int", "long", "register", "return", "short", "signed", "sizeof", "static",
        "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while",
        "inline", "restrict", "_Bool", "_Complex", "_Imaginary",
        "_Alignas", "_Alignof", "_Atomic", "_Generic", "_Noreturn",
        "_Static_assert", "_Thread_local",
        "alignas", "alignof", "bool", "constexpr", "false", "nullptr",
        "static_assert", "thread_local", "true", "typeof", "typeof_unqual",
        "_BitInt", "_Decimal32", "_Decimal64", "_Decimal128",

        // --- <stdio.h> ---
        "printf", "fprintf", "sprintf", "snprintf", "vprintf", "vfprintf", "vsprintf", "vsnprintf",
        "scanf", "fscanf", "sscanf", "vscanf", "vfscanf", "vsscanf",
        "fopen", "freopen", "fclose", "fflush", "setbuf", "setvbuf",
        "fread", "fwrite", "fgetc", "getc", "getchar", "fgets", "fputc", "putc", "putchar", "fputs", "puts", "ungetc",
        "fseek", "ftell", "rewind", "fgetpos", "fsetpos",
        "clearerr", "feof", "ferror", "perror", "remove", "rename", "tmpfile", "tmpnam",
        "FILE", "EOF", "NULL", "stdin", "stdout", "stderr",

        // --- <stdlib.h> ---
        "malloc", "calloc", "realloc", "free", "aligned_alloc",
        "atoi", "atol", "atoll", "atof", "strtol", "strtoll", "strtoul", "strtoull", "strtof", "strtod", "strtold",
        "rand", "srand",
        "exit", "quick_exit", "_Exit", "atexit", "at_quick_exit", "abort", "system", "getenv",
        "bsearch", "qsort",
        "abs", "labs", "llabs", "div", "ldiv", "lldiv",
        "mblen", "mbtowc", "wctomb", "mbstowcs", "wcstombs",
        "EXIT_SUCCESS", "EXIT_FAILURE", "RAND_MAX", "size_t",

        // --- <string.h> ---
        "memcpy", "memmove", "memset", "memcmp", "memchr",
        "strcpy", "strncpy", "strcat", "strncat", "strcmp", "strncmp", "strcoll", "strxfrm",
        "strchr", "strrchr", "strcspn", "strspn", "strpbrk", "strstr", "strtok",
        "strlen", "strerror", "strdup", "strndup",

        // --- <stdbool.h> ---
        // Note: "bool", "true", "false" are already listed under C23 keywords above.

        // --- <ctype.h> ---
        "isalnum", "isalpha", "isblank", "iscntrl", "isdigit", "isgraph",
        "islower", "isprint", "ispunct", "isspace", "isupper", "isxdigit",
        "tolower", "toupper",

        // --- <math.h> ---
        "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
        "sinh", "cosh", "tanh", "exp", "log", "log10", "log2",
        "pow", "sqrt", "cbrt", "hypot", "ceil", "floor", "round", "trunc",
        "fabs", "fmod", "fmax", "fmin", "isnan", "isinf",

        // --- <time.h> ---
        "time", "clock", "difftime", "mktime", "asctime", "ctime",
        "gmtime", "localtime", "strftime", "timespec_get", "time_t", "clock_t",

        // --- <assert.h> & <errno.h> ---
        "assert", "errno",

        // --- <stdint.h> (Common fixed-width types) ---
        "int8_t", "int16_t", "int32_t", "int64_t",
        "uint8_t", "uint16_t", "uint32_t", "uint64_t",
        "intptr_t", "uintptr_t", "ptrdiff_t",

        // more
        "basename"
    };
    size_t num_tokens = sizeof(c_tokens) / sizeof(c_tokens[0]);
    for(uint i=0;i<num_tokens;i++){
        if (strcmp(c_tokens[i],word)==0){
            return true;
        }
    }
    assert(list);


    for (uint i = 0; i < last; i++) {
        if (strcmp(list[i], word) == 0) {
            return true;
        }
    }


    return false;
}

char * existe_fonc(char ** list,char * word){    
    assert(list);
    for (uint i = 0;list[i]!=NULL; i++) {
        if (strcmp(list[i], word) == 0) {
            return list[i];
        }
    }

    return NULL;
}

bool strcopy(char ** names,uint last,char * phrase,uint ind ,uint size){
    char * newname=malloc(size*sizeof(char)+1);
    if (newname==NULL){
        fprintf(stderr,"a memory allocation error\n");
        exit(EXIT_FAILURE);
    }
    newname[size]='\0';
    uint start=ind+1-size;
    for(uint i=0;i<size;i++,start++){
        newname[i]=phrase[start];
    }
    if (!existe(names,newname,last)){
        names[last]=newname;
        return true;
    }else{
        free(newname);
        return false;
    }
}

static void add_token(char ***result, size_t *count, size_t *capacity, const char *start, size_t len) {
    if (*count + 1 >= *capacity) {
        *capacity *= 2;
        *result = realloc(*result, *capacity * sizeof(char *));
        assert(*result);
    }

    char *word = malloc(len + 1);
    assert(word);
    memcpy(word, start, len);
    word[len] = '\0';

    (*result)[(*count)++] = word;
}

char **split_c_line(const char *line) {
    size_t capacity = 25;
    size_t count = 0;
    char **result = malloc(capacity * sizeof(char *));
    assert(result);

    size_t i = 0;
    while (line[i] != '\0') {
        // 1. Ignorer les espaces, tabulations et retours à la ligne
        while (isspace((unsigned char)line[i])) {
            i++;
        }
        if (line[i] == '\0') {
            break;
        }

        // 1b. Ignorer les commentaires sur une ligne (//...)
        if (line[i] == '/' && line[i + 1] == '/') {
            break;
        }
        // 1c. Garder le contenu des chaînes "..." et caractères '...' comme un token
        if (line[i] == '"' || line[i] == '\'') {
            char quote = line[i++];
            size_t start = i;
            while (line[i] != '\0' && line[i] != quote) {
                if (line[i] == '\\' && line[i + 1] != '\0') {
                    i++;
                }
                i++;
            }
            add_token(&result, &count, &capacity, line + start, i - start);
            if (line[i] == quote) {
                i++;
            }
            continue;
        }

        // 2. Garder tout le bloc (...) en un seul élément (gère les parenthèses imbriquées)
        if (line[i] == '(') {
            size_t start = i;
            int depth = 0;
            while (line[i] != '\0') {
                if (line[i] == '"' || line[i] == '\'') {
                    char quote = line[i++];
                    while (line[i] != '\0' && line[i] != quote) {
                        if (line[i] == '\\' && line[i + 1] != '\0') {
                            i++;
                        }
                        i++;
                    }
                    if (line[i] == quote) {
                        i++;
                    }
                    continue;
                }
                if (line[i] == '(') {
                    depth++;
                } else if (line[i] == ')') {
                    depth--;
                    if (depth == 0) {
                        i++;
                        break;
                    }
                }
                i++;
            }
            add_token(&result, &count, &capacity, line + start, i - start);
        }
        // 3. Isoler les symboles de structure C
        else if (line[i] == '{' || line[i] == '}' || line[i] == ';' || line[i] == ')') {
            add_token(&result, &count, &capacity, line + i, 1);
            i++;
        }
        // 4. Mots / types / identifiants (en attachant les '*' qui suivent le type)
        else if (isalnum((unsigned char)line[i]) || line[i] == '_') {
            size_t start = i;
            while (isalnum((unsigned char)line[i]) || line[i] == '_') {
                i++;
            }
            size_t word_end = i;

            // Regarder si des '*' suivent (ex: "char **split")
            size_t lookahead = i;
            while (isspace((unsigned char)line[lookahead])) {
                lookahead++;
            }

            if (line[lookahead] == '*') {
                while (line[lookahead] == '*') {
                    lookahead++;
                }
                add_token(&result, &count, &capacity, line + start, lookahead - start);
                i = lookahead;
            } else {
                add_token(&result, &count, &capacity, line + start, word_end - start);
            }
        }
        // 5. Autres opérateurs (=, +, ==, !=, etc.)
        else {
            size_t start = i;
            while (line[i] != '\0' && !isspace((unsigned char)line[i]) &&
                   !isalnum((unsigned char)line[i]) && line[i] != '_' &&
                   line[i] != '(' && line[i] != ')' &&
                   line[i] != '{' && line[i] != '}' && line[i] != ';' &&
                   line[i] != '"' && line[i] != '\'') {
                if (line[i] == '/' && line[i + 1] == '/') {
                    break;
                }
                i++;
            }
            add_token(&result, &count, &capacity, line + start, i - start);
        }
    }

    result = realloc(result, (count + 1) * sizeof(char *));
    assert(result);
    result[count] = NULL;
    return result;
}


uint classify_comment_line(const char *line) {
    size_t i = 0;

    if (line == NULL) {
        return 0;
    }

    while (line[i] == ' ' || line[i] == '\t') {
        i++;
    }

    if (strncmp(&line[i], "//", 2) == 0) {
        return 11; /* 11 % 10 == 1 */
    }
    if (strncmp(&line[i], "/*", 2) == 0) {
        return 21; /* 21 % 10 == 1 */
    }
    if (line[i] == '*') {
        return 31; /* 31 % 10 == 1 */
    }
    if (line[i] == '#') {
        return 41; /* 41 % 10 == 1 */
    }
    if (strncmp(&line[i], "*/", 2) == 0) {
        return 51; /* 51 % 10 == 5 */
    }

    return 0;
}

int getIndex(char **names, size_t size, const char *name) {
    for (size_t i = 0; i < size; i++) {
        if (names[i] == name) {
            return (int)i;
        }
    }
    return -1;
}