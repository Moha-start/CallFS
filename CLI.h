/**
 * @file CLI.h
 * @brief Function name extraction utilities for C source files.
 *
 * @details
 * Provides helper routines to read C source files line by line, identify
 * candidate function names preceding '(' tokens, filter out C keywords,
 * standard library identifiers, and duplicates, and return a NULL-terminated
 * list of dynamically allocated strings.
 */

#ifndef CLI_H
#define CLI_H

#include <stdio.h>
#include <stdbool.h>

/**
 * @typedef uint
 * @brief Shorthand alias for an unsigned integer.
 */
typedef unsigned int uint;

typedef struct CallData { 
    char ***calls;
    size_t **lines;
} CallData;

typedef struct fonction {
    char *name;
    struct fonction **calls;
    size_t *lines;
    size_t size;
} fonction;


typedef struct flags {
    bool include_headers;
    bool include_files;
    bool allow_duplicates;
    bool allow_c_functions;
    int max_depth;
} flags;

/**
 * @brief Prints the contents of a file stream line by line to standard output.
 *
 * Reads lines up to 255 characters at a time, strips trailing carriage return
 * and newline characters ('\r', '\n'), and prints each line followed by '\n'.
 *
 * @param f Pointer to an open, readable FILE stream.
 */
void ls(FILE *f);


void trait_word(char *word, char **names, char ***fonctions, size_t **lines, size_t current_line, size_t *indexfonctions, size_t *fonctionssize);

/**
 * @brief Extracts unique user-defined function names from a C source file.
 *
 * Scans @p f line by line (up to 255 characters per line) for '(' characters,
 * extracts the preceding identifier, and filters out C keywords, standard
 * library identifiers, and duplicates. The returned array is shrunk to fit
 * and terminated with a NULL pointer.
 *
 * @param f Pointer to an open, readable FILE stream positioned at the start
 *          of the source file.
 * @return Dynamically allocated, NULL-terminated array of dynamically
 *         allocated strings. The caller is responsible for freeing each
 *         string in the array as well as the array itself.
 *
 * @note Initial internal capacity is 510 entries (2 * 255). Exceeding this
 *       limit without resizing results in undefined behavior.
 */
char **getFonctionNames(FILE *f, size_t *size);

/**
 * @brief Frees an array of @ref fonction structures and all owned resources.
 *
 * Iterates through the @p size entries of @p fonctions, freeing each entry's
 * @c name string, its @c calls pointer array, and the @ref fonction struct
 * itself, before freeing the outer @p fonctions array.
 *
 * @param fonctions Dynamically allocated array of pointers to @ref fonction
 *                  structures.
 * @param size      Number of elements in @p fonctions.
 */
void freeFonctions(fonction **fonctions, size_t size);

/**
 * @brief Frees intermediate parsing buffers and closes the source file.
 *
 * Frees each call-list pointer array in @p calls, the outer @p calls array,
 * and the outer @p names array, then closes @p f and prints a confirmation
 * message to stdout.
 *
 * @note Individual strings inside @p names (and referenced by @p calls) are
 *       intentionally not freed here, as their ownership has been transferred
 *       to the @c name fields of the @ref fonction structures.
 *
 * @param calls Array of @p size call lists returned by list_fonctions_inside().
 * @param names Array of function name pointers returned by getFonctionNames().
 * @param size  Number of entries in @p calls.
 * @param f     Open FILE stream to close.
 */
void freeMidtern(CallData *call_data, char **names, size_t size, FILE *f);

/**
 * @brief Finds all known functions called inside a given function's body.
 *
 * Rewinds @p f and scans it line by line (up to 255 characters per line) using
 * split_c_line() to locate the definition of @p name at brace depth 0. Once
 * inside its body, collects unique function references matching entries in
 * @p names until the matching closing brace is reached. The returned array is
 * shrunk to fit and terminated with a NULL pointer.
 *
 * @pre @p size must not be NULL (checked via assert).
 *
 * @param name  NULL-terminated name of the function definition to inspect.
 * @param f     Pointer to an open, readable FILE stream of the C source file.
 * @param names NULL-terminated array of known function names.
 * @param size  Output parameter receiving the number of unique called functions
 *              found (excluding the trailing NULL).
 * @return Dynamically allocated, NULL-terminated array of borrowed pointers
 *         into @p names. The caller is responsible for freeing the returned
 *         array itself, but not the strings it points to.
 */
void list_fonctions_inside(const char *name, FILE *f, char **names, size_t *size, char ***out_calls, size_t **out_lines);

/**
 * @brief Resolves string-based call lists into direct @ref fonction pointers.
 *
 * For each function in @p fonctions, allocates its @c calls array according to
 * its @c size field, looks up each called function pointer from @p calls in
 * @p names using getIndex(), and stores the corresponding @ref fonction pointer
 * in @c fonctions[i]->calls[j].
 *
 * @pre Every string pointer in @p calls[i] must exist in @p names (verified
 *      via assert).
 *
 * @param calls     Array of @p size call lists containing pointers into @p names.
 * @param fonctions Array of @p size allocated @ref fonction structures whose
 *                  @c size fields are already populated.
 * @param names     Array of @p size function name pointers aligned with
 *                  @p fonctions.
 * @param size      Total number of functions.
 */
void fillFonctions(CallData *call_data, fonction **fonctions, char **names, size_t size);

/**
 * @brief Parses a C source file from CLI arguments and builds the call graph.
 *
 * Validates that exactly one file path argument is provided, opens the file,
 * extracts all function names via getFonctionNames(), gathers each function's
 * internal calls via list_fonctions_inside(), and links them together via
 * fillFonctions(). If a function named @c "main" is present, it is swapped to
 * the last position (@c fonctions[*nb_fonctions - 1]). Intermediate buffers
 * are released and the file is closed via freeMidtern().
 *
 * @param argc         Argument count passed to main(). Must be 2.
 * @param argv         Argument vector passed to main(); @p argv[1] is the path
 *                     to the C source file to analyze.
 * @param nb_fonctions Output parameter receiving the total number of functions
 *                     extracted.
 * @return Dynamically allocated array of @p *nb_fonctions pointers to populated
 *         @ref fonction structures. The caller is responsible for freeing it
 *         with freeFonctions().
 *
 * @warning Terminates the program with EXIT_FAILURE if @p argc is not 2 or if
 *          @p argv[1] cannot be opened.
 */
fonction **getListFonctions(int argc, char *argv[], size_t *nb_fonctions);
/**
 * @brief Prints the CLI usage and options help message to stdout.
 *
 * @param prog_name Executable name (typically argv[0]).
 */
void printHelp(const char *prog_name);

/**
 * @brief Parses CLI flags into the global FLAGS struct and returns the target file path.
 *
 * Exits with EXIT_SUCCESS if -h/--help is passed, or EXIT_FAILURE on invalid
 * options or a missing file argument.
 *
 * @param argc Argument count passed to main().
 * @param argv Argument vector passed to main().
 * @return Pointer to the C source file path string in argv.
 */
const char *parseArgs(int argc, char *argv[]);

/**
 * @brief Prints the active flag configuration to stdout.
 */
void printFlags(void);
#endif /* CLI_H */
