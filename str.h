/**
 * @file str.h
 * @brief String processing, C-token lookup, and C-line tokenization utilities.
 *
 * Provides helper functions for validating identifier characters, checking
 * strings against C keywords/standard library symbols and string arrays,
 * copying unique substrings, tokenizing lines of C source code, and classifying
 * comment or preprocessor lines.
 */

#ifndef STR_H
#define STR_H

// @../CLI.c
// @../CLI.h
// @../mouve.c
// @../mouve.h

#include <stdbool.h>
#include <stddef.h>

/** @brief Convenience alias for unsigned int used across string utilities. */
typedef unsigned int uint;

/**
 * @brief Computes the length of the identifier ending at a given index.
 *
 * Scans backward from @p ind through index 0 while characters satisfy
 * is_char(). Lines starting with "//" at column 0 are ignored.
 *
 * @param phrase NULL-terminated line of text to inspect.
 * @param ind    0-based index of the last character of the candidate word.
 * @return Length of the identifier in characters, or 0 if the line starts
 *         with "//" or @p phrase[@p ind] is not a valid identifier character.
 */
uint sizeword(char *phrase, int ind);

/**
 * @brief Checks whether a character is valid in a C identifier.
 *
 * Returns true if @p c is an ASCII letter ('a'-'z', 'A'-'Z'), a digit
 * ('0'-'9'), or an underscore ('_').
 *
 * @param c The character to test.
 * @return true if @p c is alphanumeric or '_', false otherwise.
 */
bool is_char(char c);

/**
 * @brief Checks whether a word is a C keyword/standard symbol or exists in a list.
 *
 * Searches a built-in table of C keywords (C89 through C23) and common standard
 * library identifiers (<stdio.h>, <stdlib.h>, <string.h>, <ctype.h>, <math.h>,
 * <time.h>, <assert.h>, <errno.h>, <stdint.h>). If not found there, searches
 * the first @p last entries of @p list.
 *
 * @pre @p list must not be NULL (checked via assert).
 *
 * @param list Array of null-terminated strings to search.
 * @param word Null-terminated string to look up.
 * @param last Number of valid entries in @p list to inspect.
 * @return true if @p word matches a built-in C token or an entry in @p list,
 *         false otherwise.
 */
bool existe(char **list, char *word, uint last);

/**
 * @brief Searches for a word in a NULL-terminated array of strings.
 *
 * Iterates through @p list until a NULL sentinel is encountered and compares
 * each entry against @p word using strcmp().
 *
 * @pre @p list must not be NULL (checked via assert).
 *
 * @param list NULL-terminated array of null-terminated strings.
 * @param word Null-terminated string to search for.
 * @return Pointer to the matching string inside @p list, or NULL if not found.
 */
char *existe_fonc(char **list, char *word);

/**
 * @brief Extracts a substring and stores it if it is not already known.
 *
 * Allocates a new string of length @p size containing the characters from
 * @p phrase ending at index @p ind (i.e., starting at index `ind + 1 - size`).
 * Checks uniqueness via existe(names, newname, last). If unique, assigns the
 * newly allocated string to `names[last]`; otherwise frees it.
 *
 * @note Terminates the program with EXIT_FAILURE if memory allocation fails.
 *
 * @param names  Array of strings where the new substring will be stored.
 * @param last   Index in @p names at which to store the new substring (also the
 *               count of existing entries checked by existe()).
 * @param phrase Source string from which to extract the substring.
 * @param ind    Inclusive ending index of the substring in @p phrase.
 * @param size   Length of the substring to extract.
 * @return true if the substring was unique and stored at `names[last]`,
 *         false if it already existed (or was a built-in C token).
 */
bool strcopy(char **names, uint last, char *phrase, uint ind, uint size);

/**
 * @brief Splits a line of C source code into an array of tokens.
 *
 * Tokenizes @p line according to the following rules:
 * - Whitespace (spaces, tabs, newlines) is skipped between tokens.
 * - Single-line comments (`//...`) terminate scanning for the rest of the line.
 * - String (`"..."`) and character (`'...'`) literal contents are extracted as single tokens.
 * - Parenthesized groups `(...)` (including nested parentheses) are kept
 *   together as a single token.
 * - Structural characters `{`, `}`, `;`, and unmatched `)` are isolated as individual tokens.
 * - Identifiers, types, and keywords are grouped together with any immediately
 *   following pointer asterisks `*` (even if separated by whitespace, e.g.,
 *   `"char **"`).
 * - Other consecutive operator characters (`=`, `+`, `==`, `!=`, etc.) are
 *   grouped into a single token.
 *
 * @note The caller is responsible for freeing each token string and the
 *       returned array itself.
 *
 * @param line Null-terminated string containing a line of C code.
 * @return Dynamically allocated, NULL-terminated array of dynamically allocated
 *         token strings.
 */
char **split_c_line(const char *line);

/**
 * @brief Finds the index of a string pointer within an array of function names.
 *
 * Compares entries by pointer identity (`names[i] == name`) rather than string
 * contents, matching pointers previously returned by existe_fonc().
 *
 * @param names Array of function name pointers to search.
 * @param size  Number of elements in @p names.
 * @param name  Pointer to locate in @p names.
 * @return int  0-based index of the matching entry, or `-1` if not found.
 */
int getIndex(char **names, size_t size, const char *name);

/**
 * @brief Classifies whether a line begins with a comment or preprocessor marker.
 *
 * Skips leading spaces and horizontal tabs, then inspects the leading prefix
 * of @p line and returns a numeric classification code:
 * - `11` for single-line comments (`//`)
 * - `21` for block-comment openings (slash-asterisk)
 * - `31` for block-comment continuation lines (`*`)
 * - `41` for preprocessor directives (`#`)
 * - `51` for block-comment closings (asterisk-slash)
 * - `0`  for NULL or standard code lines
 *
 * @param line Null-terminated line of text to classify.
 * @return uint Classification code (`0`, `11`, `21`, `31`, `41`, or `51`).
 */
uint classify_comment_line(const char *line);

#endif /* STR_H */