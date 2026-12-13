#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "mouve.h"
#include "CLI.h"
#include "file.h"

void interactive_shell(fonction **fonctions, size_t size) {
    fonction *current = fonctions[size - 1];
    fonction *stack[SIZE];
    int top = 0;
    char line[SIZE];
    stack[top] = current;
    printf("\n=== \033[1;33mGraphe Interactif\033[0m ===\n");
    printf("Commandes :\n");
    printf("  \033[1mls\033[0m              : Lister les fonctions appelées\n");
    printf("  \033[1mls <numero>\033[0m     : Aperçu des sous-fonctions (1 niveau)\n");
    printf("  \033[1mcd ..\033[0m           : Revenir en arrière\n");
    printf("  \033[1mcd <numero>\033[0m     : Entrer dans une fonction\n");
    printf("  \033[1mline\033[0m            : Afficher à quelles lignes tous les fonction sont appelée\n");
    printf("  \033[1mline <numero>\033[0m   : Afficher à quelles lignes cette fonction est appelée\n");
    printf("  \033[1mman\033[0m             : Afficher le texte header de cette fonction\n");
    printf("  \033[1mman <numero>\033[0m    : Affiche le texte header d'un fonction\n");
    printf("  \033[1mq/quit/exit\033[0m     : Quitter\n\n");

    while (true) {
        printf("\033[1;32m[%s]\033[0m  ", current->name);

        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) == 0) continue;

        char cmd[SIZE] = {0}, arg[SIZE] = {0};
        sscanf(line, "%s %s", cmd, arg);
        if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0 || strcmp(cmd, "q") == 0) {
            break;
        }
        if (strcmp(cmd, "cd") == 0) {
            if (strcmp(arg, "..") == 0) {
                if (top > 0) current = stack[--top];
                else printf("you are at the main fonction\n");
            } else {
                int index = atoi(arg);
                if (index == 0) printf("you have giving a bad number\n");
                else {
                    current = current->calls[index - 1];
                    top++;
                    stack[top] = current;
                }
            }
        } else if (strcmp(cmd, "ls") == 0) {
            if (arg[0] == '\0') printFonctions(current);
            else {
                int index = atoi(arg);
                if (index == 0) printf("you have giving a bad number\n");
                else printFonctions(current->calls[index - 1]);
            }
        } else if (strcmp(cmd, "line") == 0) {
            if (arg[0] == '\0') {
                for (size_t index = 0; index < current->size; index++) {
                    printf("    %zu -> \033[1m%s\033[0m \n", current->lines[index], current->calls[index]->name);
                }
            } else {
                int index = atoi(arg);
                if (index == 0) printf("you have giving a bad number\n");
                else printf("    %zu -> \033[1m%s\033[0m\n", current->lines[index - 1], current->calls[index - 1]->name);
            }
        } else if (strcmp(cmd, "cat") == 0) {
            printf("HELLO\n");
            assert(Fname);
            FILE *f = OpenFile(Fname, "r", false);
            if (f == NULL) {
                perror("OpenFile");
                continue;
            }
            printf("%s\n", Fname);
            ls(f);
            CloseFile(f);
        } else if (strcmp(cmd, "man") == 0) {
            if (arg[0] == '\0') {
                printf("%s\n", current->header ? current->header : "No documentation available.");
            } else {
                int index = atoi(arg);
                if (index <= 0 || (size_t)index > current->size) {
                    printf("you have giving a bad number\n");
                } else {
                    const char *doc = current->calls[index - 1]->header;
                    printf("%s\n", doc ? doc : "No documentation available.");
                }
            }
        }
    }
}

void printFonctions(fonction *current) {
    assert(current);
    printf("  \033[1m%s\033[0m : \n", current->name);
    if (current->size == 0) {
        printf("    \033[1mthis fonction don't call any others\033[0m \n");
    }
    for (size_t i = 0; i < current->size; i++) {
        printf("    \033[1m%zu\033[0m -> %s\n", i + 1, current->calls[i]->name);
    }
}