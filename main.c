#include <stdlib.h>
#include "CLI.h"
#include "mouve.h"

int main(int argc, char **argv) {
    size_t nb_fonctions = 0;
    fonction **fonctions = getListFonctions(argc, argv, &nb_fonctions);
    interactive_shell(fonctions, nb_fonctions);
    get_header(fonctions[0]);
    freeFonctions(fonctions, nb_fonctions);

    return EXIT_SUCCESS;
}