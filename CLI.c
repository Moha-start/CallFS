#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include "str.h"
#include "CLI.h"

flags flages = {
    .include_headers = false,
    .include_files = false,
    .allow_duplicates = false,
    .allow_c_functions = false,
    .max_depth = -1
};
char *Fname = NULL;

void ls(FILE *f) {
    char line[256];
    while (fgets(line, sizeof(line), f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        printf("%s\n", line);
    }
}

char **getFonctionNames(FILE *f, size_t *size) {
    char **names = malloc(2 * 255 * sizeof(char *));
    size_t last = 0;
    char line[256];
    uint indline = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        indline++;
        line[strcspn(line, "\r\n")] = '\0';

        for (uint i = 0; line[i] != '\0'; i++) {
            if (line[i] == '(') {
                if (i == 0) {
                    continue;
                }
                uint ind = i - 1;
                while (ind != 0 && line[ind] == ' ') ind--;

                uint word_size = sizeword(line, ind);
                if (word_size != 0) {
                    if (strcopy(names, last, line, ind, word_size)) last++;
                }
            }
        }
    }
    names = realloc(names, (last + 1) * sizeof(char *));
    names[last] = NULL;
    if (size != NULL) {
        *size = last;
    }
    return names;
}

static void free_words(char **words) {
    for (size_t i = 0; words[i] != NULL; i++) {
        free(words[i]);
    }
    free(words);
}

void trait_word(char *word, char **names, char ***fonctions, size_t **lines,size_t current_line, size_t *indexfonctions, size_t *fonctionssize) {
    size_t len = strlen(word);

    if (len >= 2 && word[0] == '(' && word[len - 1] == ')') {
        char *inner = malloc(len - 1);
        assert(inner);
        memcpy(inner, word + 1, len - 2);
        inner[len - 2] = '\0';

        char **inner_words = split_c_line(inner);
        for (size_t i = 0; inner_words[i] != NULL; i++) {
            trait_word(inner_words[i], names, fonctions, lines, current_line, indexfonctions, fonctionssize);
        }
        free_words(inner_words);
        free(inner);
    } else {
        char *fonc = existe_fonc(names, word);

        if (fonc != NULL && !existe(*fonctions, fonc, *indexfonctions)) {
            if (*indexfonctions >= *fonctionssize) {
                *fonctionssize *= 2;
                *fonctions = realloc(*fonctions, (*fonctionssize) * sizeof(char *));
                *lines = realloc(*lines, (*fonctionssize) * sizeof(size_t));
                assert(*fonctions);
                assert(*lines);
            }
            (*fonctions)[*indexfonctions] = fonc;
            (*lines)[*indexfonctions] = current_line;
            (*indexfonctions)++;
        }
    }
}

void list_fonctions_inside(const char *name, FILE *f, char **names, size_t *size,char ***out_calls, size_t **out_lines) {
    assert(size);
    assert(out_calls);
    assert(out_lines);
    size_t indexLine = 0;
    rewind(f);
    char line[256];
    bool inside = false;
    bool found_header = false;
    int brace_depth = 0;
    size_t fonctionssize = 256;
    char **fonctions = malloc(fonctionssize * sizeof(char *));
    size_t *lines = malloc(fonctionssize * sizeof(size_t));
    *size = 0;
    bool contnue = true;

    assert(fonctions);
    assert(lines);

    while (contnue && fgets(line, sizeof(line), f) != NULL) {
        indexLine++;
        line[strcspn(line, "\r\n")] = '\0';
        char **words = split_c_line(line);

        for (size_t i = 0; words[i] != NULL && contnue; i++) {
            if (!inside) {
                if (brace_depth == 0 && strcmp(words[i], name) == 0) {
                    if (words[i + 1] != NULL && words[i + 1][0] == '(') {
                        found_header = true;
                    }
                } else if (strcmp(words[i], ";") == 0) {
                    found_header = false;
                }

                if (strcmp(words[i], "{") == 0) {
                    brace_depth++;
                    if (found_header) {
                        inside = true;
                        found_header = false;
                    }
                } else if (strcmp(words[i], "}") == 0) {
                    brace_depth--;
                }
            } else {
                trait_word(words[i], names, &fonctions, &lines, indexLine, size, &fonctionssize);

                if (strcmp(words[i], "{") == 0) {
                    brace_depth++;
                } else if (strcmp(words[i], "}") == 0) {
                    brace_depth--;
                    if (brace_depth == 0) {
                        inside = false;
                        contnue = false;
                    }
                }
            }
        }

        free_words(words);
    }

    fonctions = realloc(fonctions, (*size + 1) * sizeof(char *));
    assert(fonctions);
    fonctions[*size] = NULL;
    *out_calls = fonctions;

    if (*size > 0) {
        lines = realloc(lines, (*size) * sizeof(size_t));
        assert(lines);
    } else {
        free(lines);
        lines = NULL;
    }
    *out_lines = lines;
}

void fillFonctions(CallData *call_data, fonction **fonctions, char **names, size_t size) {
    for (size_t i = 0; i < size; i++) {
        char **curentcalls = call_data->calls[i];
        fonction *curentfonction = fonctions[i];
        curentfonction->calls = malloc(curentfonction->size * sizeof(fonction *));
        assert(curentfonction->calls);
        curentfonction->lines = call_data->lines[i];

        for (size_t j = 0; j < curentfonction->size; j++) {
            int index = getIndex(names, size, curentcalls[j]);
            assert(index != -1);
            curentfonction->calls[j] = fonctions[index];
        }
    }
}

void freeMidtern(CallData *call_data, char **names, size_t size, FILE *f) {
    for (size_t i = 0; i < size; i++) {
        free(call_data->calls[i]);
    }
    free(call_data->calls);
    free(call_data->lines);
    free(names);
    fclose(f);
}

void freeFonctions(fonction **fonctions, size_t size) {
    for (size_t i = 0; i < size; i++) {
        free(fonctions[i]->name);
        free(fonctions[i]->calls);
        free(fonctions[i]->lines);
        free(fonctions[i]);
    }
    free(fonctions);
}

void printHelp(const char *prog_name) {
    printf("usage: %s [-h] [-H] [-i] [-d DEPTH] [-D] [-c] file\n\n", prog_name);
    printf("C function call graph analyzer.\n\n");
    printf("positional arguments:\n");
    printf("  file                  The location of the C source file to analyze.\n\n");
    printf("options:\n");
    printf("  -h, --help            show this help message and exit\n");
    printf("  -H, --headers         Include header files in the analysis.\n");
    printf("  -i, --include         Include other referenced files.\n");
    printf("  -d, --depth DEPTH     Limit the include recursion depth.\n");
    printf("  -D, --duplicates      Allow duplicate function calls.\n");
    printf("  -c, --c-functions     Include standard C library functions.\n");
}

const char *parseArgs(int argc, char *argv[]) {
    const char *filepath = NULL;

    for (int i = 1; i < argc; i++) {
        char *arg = argv[i];

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            printHelp(argv[0]);
            exit(EXIT_SUCCESS);
        } else if (strcmp(arg, "-H") == 0 || strcmp(arg, "--headers") == 0) {
            flages.include_headers = true;
        } else if (strcmp(arg, "-i") == 0 || strcmp(arg, "--include") == 0) {
            flages.include_files = true;
        } else if (strcmp(arg, "-D") == 0 || strcmp(arg, "--duplicates") == 0) {
            flages.allow_duplicates = true;
        } else if (strcmp(arg, "-c") == 0 || strcmp(arg, "--c-functions") == 0) {
            flages.allow_c_functions = true;
        } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--depth") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "error: %s requires a numeric DEPTH argument\n", arg);
                exit(EXIT_FAILURE);
            }
            char *endptr = NULL;
            long val = strtol(argv[++i], &endptr, 10);
            if (*endptr != '\0' || val <= 0) {
                fprintf(stderr, "error: invalid depth value '%s' (must be a positive integer)\n", argv[i]);
                exit(EXIT_FAILURE);
            }
            flages.max_depth = (int)val;
        } else if (arg[0] == '-') {
            fprintf(stderr, "error: unrecognized option '%s'\n", arg);
            fprintf(stderr, "Try '%s -h' for more information.\n", argv[0]);
            exit(EXIT_FAILURE);
        } else {
            if (filepath != NULL) {
                fprintf(stderr, "error: multiple files provided ('%s' and '%s')\n", filepath, arg);
                exit(EXIT_FAILURE);
            }
            filepath = arg;
        }
    }

    if (filepath == NULL) {
        fprintf(stderr, "usage: %s [-h] [-H] [-i] [-d DEPTH] [-D] [-c] file\n", argv[0]);
        fprintf(stderr, "error: the following arguments are required: file\n");
        exit(EXIT_FAILURE);
    }

    return filepath;
}

void printFlags(void) {
    printf("    \033[1mC Functions\033[0m         : \033[1m%s\033[0m\n", flages.allow_c_functions ? "true" : "false");
    printf("    \033[1mAllow Duplicates\033[0m    : \033[1m%s\033[0m\n", flages.allow_duplicates ? "true" : "false");
    printf("    \033[1mInclude Other Files\033[0m : \033[1m%s\033[0m (depth: %d)\n", flages.include_files ? "true" : "false", flages.max_depth);
    printf("    \033[1mInclude Headers\033[0m     : \033[1m%s\033[0m\n", flages.include_headers ? "true" : "false");
}

fonction **getListFonctions(int argc, char *argv[], size_t *nb_fonctions) {
    const char *filepath = parseArgs(argc, argv);
    Fname = (char *)filepath;

    FILE *f = fopen(filepath, "r");
    if (f == NULL) {
        fprintf(stderr, "you must give a valide source\n");
        exit(EXIT_FAILURE);
    }

    char **names = getFonctionNames(f, nb_fonctions);
    fonction **fonctions = malloc(*nb_fonctions * sizeof(fonction *));
    assert(fonctions);

    CallData call_data;
    call_data.calls = malloc(*nb_fonctions * sizeof(char **));
    assert(call_data.calls);
    call_data.lines = malloc(*nb_fonctions * sizeof(size_t *));
    assert(call_data.lines);

    for (size_t i = 0; i < *nb_fonctions; i++) {
        fonctions[i] = malloc(sizeof(fonction));
        assert(fonctions[i]);
        fonctions[i]->name = names[i];
        fonctions[i]->size = 0;
        call_data.calls[i] = NULL;
        call_data.lines[i] = NULL;
        list_fonctions_inside(fonctions[i]->name, f, names, &fonctions[i]->size,
                              &call_data.calls[i], &call_data.lines[i]);
    }

    fillFonctions(&call_data, fonctions, names, *nb_fonctions);

    for (size_t i = 0; i < *nb_fonctions; i++) {
        if (strcmp(fonctions[i]->name, "main") == 0) {
            fonction *tmp = fonctions[(*nb_fonctions) - 1];
            fonctions[(*nb_fonctions) - 1] = fonctions[i];
            fonctions[i] = tmp;
            break;
        }
    }

    freeMidtern(&call_data, names, *nb_fonctions, f);
    return fonctions;
}

void get_header(fonction *fn) {
    size_t size=strlen(Fname);
    char * headername=malloc((size+1)*sizeof(char));
    headername[size]='\0';
    const char *last_slash = strrchr(Fname, '/');
    const char *base = last_slash ? last_slash + 1 : Fname;
    const char *ext = strrchr(base, '.');
    size_t stop_idx = (ext && ext != base) ? (size_t)(ext - Fname) : size;

    size_t i;
    for (i = 0; i < stop_idx && i < size; i++) {
        headername[i] = Fname[i];
    }
    headername[i]='.';
    headername[i+1]='h';
    
    FILE *f = fopen(headername, "r");
    if (f == NULL) {
        fprintf(stderr, "you must give a valide source\n");
        exit(EXIT_FAILURE);
    }
        
    ls(f);
    fclose(f);
    free(headername);
    
}