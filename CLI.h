/**
 * @file CLI.h
 * @brief Core data structures, CLI argument parsing, and call-graph construction utilities.
 */

#ifndef CLI_H
#define CLI_H

#include <stdio.h>
#include <stdbool.h>

/** @brief Convenience alias for unsigned int. */
typedef unsigned int uint;

/** @brief Default buffer and initial array capacity size. */
#define SIZE 256

/**
 * @brief Intermediate storage for parsed function calls and their line numbers
 *        before pointer linking.
 */
typedef struct CallData {
    char ***calls;   /**< Array of NULL-terminated called function name lists per function. */
    size_t **lines;  /**< Array of call line-number arrays corresponding to `calls`. */
} CallData;

/**
 * @brief Node representing a C function in the call graph.
 */
typedef struct fonction {
    char *name;               /**< Dynamically allocated function name. */
    struct fonction **calls;  /**< Array of pointers to functions called by this function. */
    size_t *lines;            /**< Line numbers corresponding to each entry in `calls`. */
    size_t size;              /**< Number of recorded calls in `calls` and `lines`. */
    char *header;             /**< Extracted header declaration and doc-comment, or NULL. */
} fonction;

/**
 * @brief Configuration flags populated from command-line options.
 */
typedef struct flags {
    bool include_headers;    /**< Whether to extract documentation from `.h` files (`-H`). */
    bool include_files;      /**< Whether to include locally referenced files (`-i`). */
    bool allow_duplicates;   /**< Whether to keep duplicate calls to the same function (`-D`). */
    bool allow_c_functions;  /**< Whether to include standard C library functions (`-c`). */
    int max_depth;           /**< Maximum include recursion depth (`-d`), or `-1` for unlimited. */
} flags;

/** @brief Global CLI configuration flags. */
extern flags flages;

/** @brief Path to the active source file being analyzed (e.g., `"temp.c"`). */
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
 * and their line numbers to dynamic arrays if not already present (or always when
 * `flages.allow_duplicates` is enabled).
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
 * Releases each function's name, calls array, lines array, header documentation,
 * the `fonction` struct itself, and the top-level array.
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
 * Coordinates argument parsing, temporary file creation, function discovery,
 * call extraction, graph linking, and moves `main` (if present) to the end of
 * the returned array.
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

/**
 * @brief Deletes generated temporary files and frees the global `Fname` buffer.
 *
 * Removes the temporary source file tracked by `Fname` (and `"temp.h"` if
 * `flages.include_headers` is enabled) and resets `Fname` to NULL.
 */
void cleanupTempFiles(void);

/**
 * @brief Frees a NULL-terminated array of dynamically allocated strings.
 *
 * Iterates through `words`, frees each non-NULL string element, and then frees
 * the array pointer itself.
 *
 * @param words NULL-terminated array of heap-allocated strings to free.
 */
void free_words(char **words);

#endif /* CLI_H */