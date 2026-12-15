#include "CLI.h"
#include "str.h"


typedef struct {
    char **items;
    int *depths;
    size_t count;
    size_t cap;
} FileList;


FILE *OpenFile(const char *name, const char *type, bool header);
void CloseFile(FILE * f);
FILE *FileCreate(char *filename, flags flag);
const char *get_extension(const char *name);
uint includedFiles(char *filename, char **list, uint size, uint listIndex, bool is_c);

char *get_path(const char *filename);
void DeleteFile(char * name);
