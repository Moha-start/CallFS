#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include "str.h"
#include "CLI.h"



void ls(FILE * f){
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

void trait_word(char *word, char **names, char ***fonctions, size_t *indexfonctions, size_t *fonctionssize) {
    size_t len = strlen(word);

    if (len >= 2 && word[0] == '(' && word[len - 1] == ')') {
        char *inner = malloc(len - 1);
        assert(inner);
        memcpy(inner, word + 1, len - 2);
        inner[len - 2] = '\0';

        char **inner_words = split_c_line(inner);
        for (size_t i = 0; inner_words[i] != NULL; i++) {
            trait_word(inner_words[i], names, fonctions, indexfonctions, fonctionssize);
        }
        free_words(inner_words);
        free(inner);
    } else {
        char *fonc = existe_fonc(names, word);
        
        if (fonc != NULL && !existe(*fonctions, fonc, *indexfonctions)) {
            if (*indexfonctions >= *fonctionssize) {
                *fonctions = realloc(*fonctions, (*fonctionssize * 2) * sizeof(char *));
                *fonctionssize *= 2;
                assert(*fonctions);
            }
            (*fonctions)[*indexfonctions] = fonc;
            (*indexfonctions)++;
        }
    }
}

void list_fonctions_inside(const char *name, FILE *f, char **names, size_t *size, char ***out_calls) {
    assert(size);
    assert(out_calls);
    size_t indexLine=0;
    rewind(f);
    char line[256];
    bool inside = false;
    bool found_header = false;
    int brace_depth = 0;
    size_t fonctionssize = 256;
    char **fonctions = malloc(fonctionssize * sizeof(char *));
    *size = 0;
    bool contnue = true;

    assert(fonctions);

    while (contnue && fgets(line, sizeof(line), f) != NULL) {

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
                trait_word(words[i], names, &fonctions, size, &fonctionssize);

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
        indexLine++;
    }
    
    fonctions = realloc(fonctions, (*size + 1) * sizeof(char *));
    assert(fonctions);
    fonctions[*size] = NULL;
    *out_calls = fonctions;
}

void fillFonctions(CallData *call_data, fonction **fonctions, char **names, size_t size) {
    for (size_t i = 0; i < size; i++) {
        char **curentcalls = call_data->calls[i];
        fonction *curentfonction = fonctions[i];
        curentfonction->calls = malloc(curentfonction->size * sizeof(fonction *));
        assert(curentfonction->calls);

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

void freeFonctions(fonction ** fonctions,size_t size){
    for (size_t i=0;i<size;i++){
        free(fonctions[i]->name);
        free(fonctions[i]->calls);
        free(fonctions[i]);
    }
    free(fonctions);
}

fonction **getListFonctions(int argc, char *argv[], size_t *nb_fonctions) {
    if (argc != 2) {
        fprintf(stderr, "you must give only 1 arguments\n");
        exit(EXIT_FAILURE);
    }
    FILE *f = fopen(argv[1], "r");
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
    call_data.lines = calloc(*nb_fonctions, sizeof(size_t));
    assert(call_data.lines);

    for (size_t i = 0; i < *nb_fonctions; i++) {
        fonctions[i] = malloc(sizeof(fonction));
        assert(fonctions[i]);
        fonctions[i]->name = names[i];
        fonctions[i]->size = 0;
        call_data.calls[i] = NULL;
        list_fonctions_inside(fonctions[i]->name, f, names, &fonctions[i]->size, &call_data.calls[i]);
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