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

    // Add the starting file at index 0 (applying the is_c / header rule)
    if (listIndex == 0 && size > 0) {
        char start_name[SIZE];
        int written = snprintf(start_name, sizeof(start_name), "%s", filename);
        if (written > 0 && (size_t)written < sizeof(start_name)) {
            size_t len = (size_t)written;
            if (is_c && len >= 2 && start_name[len - 2] == '.' && start_name[len - 1] == 'h') {
                start_name[len - 1] = 'c';
            } else if (!is_c && len >= 2 && start_name[len - 2] == '.' && start_name[len - 1] == 'c') {
                start_name[len - 1] = 'h';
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

        char *p = line;
        while (isspace((unsigned char)*p)) {
            p++;
        }

        if (*p != '#') {
            continue;
        }

        char **word = split_c_line(p);
        if (word != NULL) {
            size_t word_size = 0;
            while (word[word_size] != NULL) {
                word_size++;
            }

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

void DeleteFile(char * name){
    assert(name);
    if(remove(name)!=0){
        fprintf(stderr,"the diletion was bad\n");
    }
}


static void file_list_init(FileList *list) {
    list->items = NULL;
    list->depths = NULL;
    list->count = 0;
    list->cap = 0;
}

static bool file_list_contains(const FileList *list, const char *path) {
    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->items[i], path) == 0) {
            return true;
        }
    }
    return false;
}

static bool file_list_add(FileList *list, const char *path, int depth) {
    if (!path || file_list_contains(list, path)) {
        return false;
    }
    if (list->count >= list->cap) {
        size_t new_cap = list->cap == 0 ? 16 : list->cap * 2;
        char **new_items = realloc(list->items, new_cap * sizeof(char *));
        int *new_depths = realloc(list->depths, new_cap * sizeof(int));
        assert(new_items && new_depths);
        list->items = new_items;
        list->depths = new_depths;
        list->cap = new_cap;
    }
    size_t len = strlen(path) + 1;
    char *copy = malloc(len);
    assert(copy);
    memcpy(copy, path, len);
    list->items[list->count] = copy;
    list->depths[list->count] = depth;
    list->count++;
    return true;
}

static void file_list_free(FileList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i]);
    }
    free(list->items);
    free(list->depths);
    list->items = NULL;
    list->depths = NULL;
    list->count = 0;
    list->cap = 0;
}

static char *replace_ext(const char *path, char new_ext) {
    size_t len = strlen(path);
    if (len < 2 || path[len - 2] != '.' || (path[len - 1] != 'c' && path[len - 1] != 'h')) {
        return NULL;
    }
    char *res = malloc(len + 1);
    assert(res);
    memcpy(res, path, len + 1);
    res[len - 1] = new_ext;
    return res;
}

static char *join_path(const char *dir, const char *rel) {
    if (!dir || rel[0] == '/' || rel[0] == '\\') {
        size_t len = strlen(rel) + 1;
        char *res = malloc(len);
        assert(res);
        memcpy(res, rel, len);
        return res;
    }
    size_t dir_len = strlen(dir);
    size_t rel_len = strlen(rel);
    char *res = malloc(dir_len + rel_len + 1);
    assert(res);
    memcpy(res, dir, dir_len);
    memcpy(res + dir_len, rel, rel_len + 1);
    return res;
}

static bool extract_local_include(const char *line, char *out, size_t out_size) {
    const char *p = line;
    while (isspace((unsigned char)*p)) p++;
    if (*p != '#') return false;
    p++;
    while (isspace((unsigned char)*p)) p++;
    if (strncmp(p, "include", 7) != 0) return false;
    p += 7;
    if (*p != '"' && !isspace((unsigned char)*p)) return false;
    while (isspace((unsigned char)*p)) p++;
    if (*p != '"') return false;
    p++;

    const char *end = strchr(p, '"');
    if (!end || end == p) return false;

    size_t len = (size_t)(end - p);
    if (len >= out_size) return false;
    memcpy(out, p, len);
    out[len] = '\0';
    return true;
}

static void collect_files(const char *start_file, flags flag, FileList *c_files, FileList *h_files) {
    FileList queue;
    file_list_init(&queue);

    file_list_add(c_files, start_file, 0);
    file_list_add(&queue, start_file, 0);

    if (flag.include_headers) {
        char *start_h = replace_ext(start_file, 'h');
        if (start_h) {
            FILE *probe = fopen(start_h, "r");
            if (probe) {
                CloseFile(probe);
                file_list_add(h_files, start_h, 0);
                file_list_add(&queue, start_h, 0);
            }
            free(start_h);
        }
    }

    for (size_t q = 0; q < queue.count; q++) {
        if (!flag.include_files && !flag.include_headers) {
            break;
        }

        int cur_depth = queue.depths[q];
        if (flag.max_depth > 0 && cur_depth >= flag.max_depth) {
            continue;
        }

        const char *cur_file = queue.items[q];
        FILE *f = fopen(cur_file, "r");
        if (!f) {
            continue;
        }

        char *dir = get_path(cur_file);
        char line[SIZE];
        char inc_name[SIZE];

        while (fgets(line, sizeof(line), f) != NULL) {
            if (!extract_local_include(line, inc_name, sizeof(inc_name))) {
                continue;
            }

            char *full_inc = join_path(dir, inc_name);
            int next_depth = cur_depth + 1;
            const char *inc_ext = get_extension(full_inc);
            bool inc_is_h = (inc_ext != NULL && strcmp(inc_ext, ".h") == 0);

            if (flag.include_headers && inc_is_h) {
                file_list_add(h_files, full_inc, next_depth);
            }
            file_list_add(&queue, full_inc, next_depth);

            if (flag.include_files) {
                char *c_twin = replace_ext(full_inc, 'c');
                if (c_twin) {
                    FILE *probe = fopen(c_twin, "r");
                    if (probe) {
                        CloseFile(probe);
                        file_list_add(c_files, c_twin, next_depth);
                        file_list_add(&queue, c_twin, next_depth);
                    }
                    free(c_twin);
                } else {
                    file_list_add(c_files, full_inc, next_depth);
                }
            }

            free(full_inc);
        }

        free(dir);
        CloseFile(f);
    }

    file_list_free(&queue);
}

static void copy_list_to_file(FILE *f_temp, const FileList *list) {
    char line[SIZE];
    for (size_t i = 0; i < list->count; i++) {
        FILE *forg = fopen(list->items[i], "r");
        //fprintf(stderr, "[temp] %s -> %s\n", list->items[i], forg ? "OK" : "FAILED");
        if (!forg) {
            continue;
        }
        while (fgets(line, sizeof(line), forg) != NULL) {
            fputs(line, f_temp);
        }
        fputc('\n', f_temp);
        CloseFile(forg);
    }
}

FILE *FileCreate(char *filename, flags flag) {
    assert(filename);

    FILE *check = OpenFile(filename, "r", false);
    CloseFile(check);

    const char *temp_c = "temp.c";
    free(Fname);
    size_t len = strlen(temp_c) + 1;
    Fname = malloc(len);
    if (!Fname) {
        return NULL;
    }
    memcpy(Fname, temp_c, len);

    FileList c_files, h_files;
    file_list_init(&c_files);
    file_list_init(&h_files);
    collect_files(filename, flag, &c_files, &h_files);

    FILE *f_temp = OpenFile(temp_c, "w+", false);
    copy_list_to_file(f_temp, &c_files);
    fflush(f_temp);
    rewind(f_temp);

    if (flag.include_headers) {
        FILE *f_temp_h = OpenFile("temp.h", "w", false);
        copy_list_to_file(f_temp_h, &h_files);
        CloseFile(f_temp_h);
    }

    file_list_free(&c_files);
    file_list_free(&h_files);
    return f_temp;
}
