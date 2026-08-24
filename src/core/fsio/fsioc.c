#include "fsioc.h"

#include <stdlib.h>
#include <stdio.h>

/* config is always JSON, cast to char */
char* readConfig(const char* filename) {

    char path[128];
    snprintf(path, sizeof(path), "assets/config/%s", filename);
    FILE* cfg = fopen(path, "rb");
    if (!cfg) {
        printf("CONFIG LOADER ERROR: could not find or load file passed to readConfig()");
        return NULL;
    }

    fseek(cfg, 0, SEEK_END);
    long fileSize = ftell(cfg);
    fseek(cfg, 0, SEEK_SET);

    char* buf = (char*)malloc(fileSize + 1); /* explicit cast, since my LSP in in C++ mode & wont stop bothering me about it */
    if (!buf) {
        printf("CONFIG LOADER ERROR: memory allocation failed\n");
        fclose(cfg);
        return NULL;
    }

    size_t bytesRead = fread(buf, 1, fileSize, cfg);
    if (bytesRead != fileSize) {
        printf("CONFIG LOADER ERROR: failed to read entire file\n");
        free(buf);
        fclose(cfg);
        return NULL;
    }

    fclose(cfg);

    return buf;  // Caller must free()
}
