#ifndef CLI_H
#define CLI_H


#include <stdio.h>
#include <stdbool.h>

typedef unsigned int uint;
#define SIZE 256
typedef struct CallData {
    char ***calls;
    size_t **lines;
} CallData;

typedef struct fonction {
    char *name;
    struct fonction **calls;
    size_t *lines;
    size_t size;
    char * header;
} fonction;

typedef struct flags {
    bool include_headers;
    bool include_files;
    bool allow_duplicates;
    bool allow_c_functions;
    int max_depth;
} flags;

extern flags flages;
extern char *Fname;

void ls(FILE *f);

void trait_word(char *word, char **names, char ***fonctions, size_t **lines,
                size_t current_line, size_t *indexfonctions, size_t *fonctionssize);

char **getFonctionNames(FILE *f, size_t *size);

void freeFonctions(fonction **fonctions, size_t size);

void freeMidtern(CallData *call_data, char **names, size_t size, FILE *f);

void list_fonctions_inside(const char *name, FILE *f, char **names, size_t *size,
                           char ***out_calls, size_t **out_lines);

void fillFonctions(CallData *call_data, fonction **fonctions, char **names, size_t size);

fonction **getListFonctions(int argc, char *argv[], size_t *nb_fonctions);

void printHelp(const char *prog_name);

const char *parseArgs(int argc, char *argv[]);

void printFlags(void);
void get_header(fonction *fn);
#endif /* CLI_H */