#include "file.h"
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>


FILE *OpenFile(const char *name, const char *type, bool header) {
    assert(name);
    assert(type);

    if (header) {
        size_t size = strlen(name);
        char *headername = malloc((size + 3) * sizeof(char));
        assert(headername);

        const char *last_slash = strrchr(name, '/');
        const char *base = last_slash ? last_slash + 1 : name;
        const char *ext = strrchr(base, '.');
        size_t stop_idx = (ext && ext != base) ? (size_t)(ext - name) : size;

        memcpy(headername, name, stop_idx);
        headername[stop_idx] = '.';
        headername[stop_idx + 1] = 'h';
        headername[stop_idx + 2] = '\0';

        FILE *f = fopen(headername, type);
        if (f == NULL) {
            fprintf(stderr, "Error: could not open '%s'\n", headername);
            free(headername);
            exit(EXIT_FAILURE);
        }
        free(headername);
        return f;
    }

    FILE *f = fopen(name, type);
    if (f == NULL) {
        fprintf(stderr, "Error: could not open '%s'\n", name);
        exit(EXIT_FAILURE);
    }
    return f;
}

const char *get_extension(const char *name) {
    if (!name) {
        return NULL;
    }

    const char *dot = strrchr(name, '.');
    const char *slash = strrchr(name, '/');

    // No dot, dot is the first char (".bashrc"), or dot is in a directory ("v1.0/file")
    if (!dot || dot == name || (slash && dot < slash)) {
        return NULL;
    }

    // Hidden file inside a directory ("/path/.bashrc")
    if (slash && dot == slash + 1) {
        return NULL;
    }

    // Trailing dot with nothing after it ("file.")
    if (dot[1] == '\0') {
        return NULL;
    }

    return dot; // Points to ".ext" (use `dot + 1` if you want "ext" without the dot)
}
void CloseFile(FILE * f){
    assert(f);
    fclose(f);
}
uint includedFiles(char *filename, char **list, uint size, uint listIndex, bool is_c) {
    if (!filename) {
        return listIndex;
    }

    // Add the starting file at index 0 (applying the is_c rule)
    if (listIndex == 0 && size > 0) {
        char start_name[SIZE];
        int written = snprintf(start_name, sizeof(start_name), "%s", filename);
        if (written > 0 && (size_t)written < sizeof(start_name)) {
            size_t len = (size_t)written;
            if (is_c && len >= 2 && start_name[len - 2] == '.' && start_name[len - 1] == 'h') {
                start_name[len - 1] = 'c';
            }
            if (strcopy(list, listIndex, start_name, len - 1, len)) {
                listIndex++;
            }
        }
    }

    FILE *f = OpenFile(filename, "r", false);
    if (!f) {
        return listIndex;
    }

    char line[SIZE];
    while (fgets(line, sizeof(line), f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';

        // Skip leading whitespace
        char *p = line;
        while (isspace((unsigned char)*p)) {
            p++;
        }

        // Skip empty lines, comments, and anything that isn't a preprocessor line
        if (*p != '#') {
            continue;
        }

        char **word = split_c_line(p);
        if (word != NULL) {
            size_t word_size = 0;
            while (word[word_size] != NULL) {
                word_size++;
            }

            // Verify it is specifically `#include "file.h"` (tokens: "#", "include", "file.h")
            if (word_size == 3 && strcmp(word[0], "#") == 0 && strcmp(word[1], "include") == 0) {
                size_t len = strlen(word[2]);
                if (len > 0 && listIndex < size) {
                    if (is_c && len >= 2 && word[2][len - 2] == '.' && word[2][len - 1] == 'h') {
                        word[2][len - 1] = 'c';
                    }
                    if (strcopy(list, listIndex, word[2], len - 1, len)) {
                        listIndex++;
                    }
                }
            }

            free_words(word);
        }
    }

    CloseFile(f);
    return listIndex;
}
char *get_path(const char *filename) {
    if (!filename) {
        return NULL;
    }

    const char *last_slash = strrchr(filename, '/');
    const char *last_backslash = strrchr(filename, '\\');

    // Support both '/' (Linux/macOS) and '\' (Windows)
    if (last_backslash && (!last_slash || last_backslash > last_slash)) {
        last_slash = last_backslash;
    }

    // No path separator found -> only a filename
    if (!last_slash) {
        return NULL;
    }

    // Include the trailing slash in the copied substring
    size_t path_len = (size_t)(last_slash - filename) + 1;
    char *path = malloc(path_len + 1);
    if (!path) {
        return NULL;
    }

    memcpy(path, filename, path_len);
    path[path_len] = '\0';
    return path;
}


FILE *FileCreate(char *filename, flags flag) {
    assert(filename);
    const char *ext = get_extension(filename);
    char tempname[SIZE];

    int written = snprintf(tempname, sizeof(tempname), "temp%s", ext ? ext : "");
    if (written < 0 || (size_t)written >= sizeof(tempname)) {
        return NULL;
    }

    free(Fname);
    size_t len = strlen(tempname) + 1;
    Fname = malloc(len);
    if (!Fname) {
        return NULL;
    }
    memcpy(Fname, tempname, len);

    // Open in "w+" so the caller can rewind() and read from it after creation
    FILE *f_temp = OpenFile(tempname, "w+", false);

    if (!flag.include_files) {
        FILE *forg = OpenFile(filename, "r", false);
        char line[SIZE];
        while (fgets(line, sizeof(line), forg) != NULL) {
            fputs(line, f_temp);
        }
        CloseFile(forg);
        rewind(f_temp);
        return f_temp;
    }

    uint cap = flag.max_depth > 0 ? (uint)flag.max_depth : 32;
    char **filenames = malloc(cap * sizeof(char *));
    assert(filenames);

    uint lastused = includedFiles(filename, filenames, cap, 0, true);
    char *path = get_path(filename);

    for (uint i = 0; i < lastused; i++) {
        char *full_name = NULL;
        bool allocated_full = false;

        if (path == NULL || i == 0) {
            full_name = filenames[i];
        } else {
            size_t path_len = strlen(path);
            size_t name_len = strlen(filenames[i]);
            size_t size = path_len + name_len;
            full_name = malloc((size + 1) * sizeof(char));
            assert(full_name);
            memcpy(full_name, path, path_len);
            memcpy(full_name + path_len, filenames[i], name_len);
            full_name[size] = '\0';
            allocated_full = true;
        }

        // Use fopen() directly so header-only modules (without a .c file) are skipped safely
        FILE *forg = fopen(full_name, "r");
        if (forg) {
            char line[SIZE];
            while (fgets(line, sizeof(line), forg) != NULL) {
                fputs(line, f_temp);
            }
            fputc('\n', f_temp);
            CloseFile(forg);
        }

        if (allocated_full) {
            free(full_name);
        }
        free(filenames[i]);
    }

    free(path);
    free(filenames);
    rewind(f_temp);
    return f_temp;
}
void DeleteFile(char * name){
    assert(name);
    if(remove(name)!=0){
        fprintf(stderr,"the diletion was bad\n");
    }
}