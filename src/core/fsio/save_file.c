#include "save_file.h"

#include <jansson/jansson.h>

/*
enum SaveReadStatus {
    SAVE_READ_OK,
    SAVE_READ_CORRUPTED,
    SAVE_READ_MALFORMED,
    SAVE_READ_MISSING
}

enum SaveWriteStatus {
    SAVE_WRITE_OK,
    SAVE_WRITE_PREMATURE_EXIT,
    SAVE_WRITE_MALFORMED,
    SAVE_WRITE_MISSING
}*/

SaveReadStatus readSave(const char* file) {
    size_t i;
    char* json;

    json_t* root;
    json_error_t error;

    root = json_loads(json, 0, &error);

}



SaveWriteStatus writeSave(const char* file);
