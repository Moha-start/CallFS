/**
 * @file mouve.h
 * @brief Interactive call-graph navigation shell and display helpers.
 */

#ifndef MOUVE_H
#define MOUVE_H

#include "CLI.h"

/**
 * @brief Prints a function's name and a numbered list of all functions it calls.
 *
 * Displays a fallback message if `current` makes no outgoing function calls.
 *
 * @pre `current` must not be NULL (checked via assert).
 *
 * @param current Pointer to the `fonction` node to display.
 */
void printFonctions(fonction *current);

/**
 * @brief Starts an interactive REPL shell to explore the parsed function call graph.
 *
 * Begins at `fonctions[size - 1]` (typically `main`) and supports the commands
 * `ls [n]`, `cd <n|..>`, `line [n]`, `man [n]`, `cat`, and `q`/`quit`/`exit`.
 * Maintains a navigation stack to step into and back out of called functions.
 *
 * @param fonctions Array of pointers to all parsed `fonction` nodes.
 * @param size      Total number of elements in `fonctions`.
 */
void interactive_shell(fonction **fonctions, size_t size);

#endif /* MOUVE_H */