/**
 * @file file.h
 * @brief File I/O, path manipulation, include discovery, and temporary file management.
 */

#ifndef FILE_H
#define FILE_H

#include "CLI.h"
#include "str.h"

/**
 * @brief Dynamic list of file paths paired with their include recursion depths.
 */
typedef struct {
    char **items;  /**< Dynamically allocated array of file path strings. */
    int *depths;   /**< Recursion depth corresponding to each entry in `items`. */
    size_t count;  /**< Number of stored file paths. */
    size_t cap;    /**< Current allocated capacity of `items` and `depths`. */
} FileList;

/**
 * @brief Opens a source or header file stream, exiting on failure.
 *
 * When `header` is true, replaces the extension of `name` (or appends one if
 * none exists) with `.h` before calling `fopen()`. Prints an error message to
 * `stderr` and exits with `EXIT_FAILURE` if the file cannot be opened.
 *
 * @param name   Path to the target file.
 * @param type   File open mode string passed to `fopen()` (e.g., `"r"`, `"w+"`).
 * @param header If true, opens the `.h` file corresponding to `name`.
 * @return FILE* Pointer to the newly opened file stream.
 */
FILE *OpenFile(const char *name, const char *type, bool header);

/**
 * @brief Closes an open file stream.
 *
 * Asserts that `f` is non-NULL before calling `fclose()`.
 *
 * @param f Pointer to the open FILE stream to close.
 */
void CloseFile(FILE *f);

/**
 * @brief Creates temporary aggregated source (`temp.c`) and optional header (`temp.h`) files.
 *
 * Validates that `filename` exists, sets the global `Fname` to `"temp.c"`, and
 * populates `temp.c` (plus `temp.h` when `flag.include_headers` is enabled) with
 * the contents of `filename` and any locally included files according to `flag`.
 *
 * @param filename Path to the starting C source file.
 * @param flag     CLI configuration flags controlling header and include collection.
 * @return FILE*   Open `"w+"` FILE stream to `temp.c`, rewound to the beginning,
 *                 or NULL on allocation failure.
 */
FILE *FileCreate(char *filename, flags flag);

/**
 * @brief Returns a pointer to the file extension within a filename.
 *
 * Locates the last `.` in the basename of `name`. Ignores dots in directory
 * names, leading dots on hidden files (e.g., `.bashrc`), and trailing dots.
 *
 * @param name Null-terminated file path or filename.
 * @return const char* Pointer to the extension including the leading `.` (e.g., `".c"`),
 *                     or NULL if no valid extension exists.
 */
const char *get_extension(const char *name);

/**
 * @brief Scans a file for local `#include "..."` directives and collects referenced filenames.
 *
 * Inserts `filename` at index 0 when `listIndex == 0`, then parses `#include`
 * lines from `filename` and appends unique targets into `list` up to `size`.
 * When `is_c` is true, `.h` extensions are converted to `.c`.
 *
 * @param filename  Path to the file to scan.
 * @param list      Array of strings used to store discovered filenames.
 * @param size      Maximum capacity of `list`.
 * @param listIndex Next available index in `list`.
 * @param is_c      If true, rewrites `.h` filenames to `.c`; otherwise preserves headers.
 * @return uint     Updated index representing the total number of entries in `list`.
 */
uint includedFiles(char *filename, char **list, uint size, uint listIndex, bool is_c);

/**
 * @brief Extracts the directory prefix from a file path.
 *
 * Supports both `/` and `\` path separators and retains the trailing separator
 * in the returned string.
 *
 * @note The caller is responsible for freeing the returned string.
 *
 * @param filename Null-terminated file path.
 * @return char*   Newly allocated directory prefix string, or NULL if `filename`
 *                 is NULL, contains no path separator, or allocation fails.
 */
char *get_path(const char *filename);

/**
 * @brief Deletes a file from disk.
 *
 * Asserts that `name` is non-NULL, invokes `remove()`, and writes an error
 * message to `stderr` if the deletion fails.
 *
 * @param name Path to the file to remove.
 */
void DeleteFile(char *name);

#endif /* FILE_H */