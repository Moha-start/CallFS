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
    char *header;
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

/**
 * @brief Prints the contents of an open file stream line by line to stdout.
 *
 * @param f Pointer to an open FILE stream to read from.
 */
void ls(FILE *f);

/**
 * @brief Checks if a token matches a known function name and records its call and line number.
 *
 * Recursively unwraps parenthesized expressions and appends matched function names
 * and their line numbers to dynamic arrays if not already present.
 *
 * @param word            The token or parenthesized expression to evaluate.
 * @param names           NULL-terminated array of known function names.
 * @param fonctions       Pointer to the dynamic array of matched function names.
 * @param lines           Pointer to the dynamic array of line numbers corresponding to matches.
 * @param current_line    The current line number being parsed in the source file.
 * @param indexfonctions  Pointer to the current count of recorded function calls.
 * @param fonctionssize   Pointer to the allocated capacity of the `fonctions` and `lines` arrays.
 */
void trait_word(char *word, char **names, char ***fonctions, size_t **lines,
                size_t current_line, size_t *indexfonctions, size_t *fonctionssize);

/**
 * @brief Extracts all candidate function names from a C source file.
 *
 * Scans the file for identifiers immediately preceding an opening parenthesis '('.
 *
 * @param f     Pointer to the open C source FILE stream.
 * @param size  Optional pointer to store the total number of extracted names.
 * @return char** Dynamically allocated NULL-terminated array of function name strings.
 */
char **getFonctionNames(FILE *f, size_t *size);

/**
 * @brief Frees all memory allocated for an array of `fonction` structures.
 *
 * @param fonctions Array of pointers to `fonction` structs to free.
 * @param size      Number of elements in the `fonctions` array.
 */
void freeFonctions(fonction **fonctions, size_t size);

/**
 * @brief Frees intermediate parsing structures and closes the source file.
 *
 * @param call_data Pointer to the `CallData` struct holding temporary call arrays and line numbers.
 * @param names     Array of function name strings (individual strings are owned by `fonction` structs).
 * @param size      Number of functions in `call_data`.
 * @param f         Open FILE stream to close.
 */
void freeMidtern(CallData *call_data, char **names, size_t size, FILE *f);

/**
 * @brief Identifies all function calls made within the body of a specified function.
 *
 * Locates the definition of `name` in `f`, tracks brace depth to isolate its body,
 * and collects all calls to functions listed in `names`.
 *
 * @param name       Name of the enclosing function to inspect.
 * @param f          Pointer to the open C source FILE stream.
 * @param names      NULL-terminated array of known function names to match against.
 * @param size       Pointer to store the number of function calls found inside `name`.
 * @param out_calls  Output pointer for the dynamically allocated NULL-terminated array of called function names.
 * @param out_lines  Output pointer for the dynamically allocated array of line numbers for each call.
 */
void list_fonctions_inside(const char *name, FILE *f, char **names, size_t *size,
                           char ***out_calls, size_t **out_lines);

/**
 * @brief Resolves string function call names into direct `fonction` struct pointers.
 *
 * Populates each `fonction`'s `calls` and `lines` arrays, and optionally fetches
 * header documentation if `flages.include_headers` is enabled.
 *
 * @param call_data Pointer to the intermediate `CallData` containing call names and line numbers.
 * @param fonctions Array of `fonction` struct pointers to populate.
 * @param names     Array of function names corresponding to the indices of `fonctions`.
 * @param size      Total number of functions.
 */
void fillFonctions(CallData *call_data, fonction **fonctions, char **names, size_t size);

/**
 * @brief Parses CLI arguments and builds the complete function call graph for a C source file.
 *
 * Coordinates argument parsing, function discovery, call extraction, graph linking,
 * and moves `main` (if present) to the end of the returned array.
 *
 * @param argc          Argument count from `main`.
 * @param argv          Argument vector from `main`.
 * @param nb_fonctions  Output pointer to store the total number of functions parsed.
 * @return fonction**   Dynamically allocated array of populated `fonction` struct pointers.
 */
fonction **getListFonctions(int argc, char *argv[], size_t *nb_fonctions);

/**
 * @brief Displays CLI usage instructions and available option flags to stdout.
 *
 * @param prog_name Name of the executable (typically `argv[0]`).
 */
void printHelp(const char *prog_name);

/**
 * @brief Parses command-line arguments, updates global `flages`, and validates input.
 *
 * Exits the program on `--help` or invalid/missing arguments.
 *
 * @param argc          Argument count from `main`.
 * @param argv          Argument vector from `main`.
 * @return const char*  Path to the target C source file provided on the command line.
 */
const char *parseArgs(int argc, char *argv[]);

/**
 * @brief Prints the active CLI configuration flags in formatted bold text to stdout.
 */
void printFlags(void);

/**
 * @brief Extracts a function's declaration and preceding doc-comment from its corresponding `.h` file.
 *
 * For `main`, assigns a default documentation block. For other functions, opens the header
 * matching `Fname` (replacing the extension with `.h`), locates the function declaration,
 * and prepends any immediately preceding comment block into `fn->header`.
 *
 * @param fn Pointer to the `fonction` struct whose `header` field will be populated.
 */
void get_header(fonction *fn);

void cleanupTempFiles(void);
void free_words(char **words);
#endif /* CLI_H */
