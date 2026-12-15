#include <stdlib.h>
#include "CLI.h"
#include "mouve.h"

int main(int argc, char **argv) {
    size_t nb_fonctions = 0;
    fonction **fonctions = getListFonctions(argc, argv, &nb_fonctions);
    interactive_shell(fonctions, nb_fonctions);
    freeFonctions(fonctions, nb_fonctions);
    cleanupTempFiles();

    return EXIT_SUCCESS;
}