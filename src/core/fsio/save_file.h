#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SaveReadStatus {
    SAVE_READ_OK,
    SAVE_READ_CORRUPTED,
    SAVE_READ_MALFORMED,
    SAVE_READ_MISSING
} SaveReadStatus;

typedef enum SaveWriteStatus {
    SAVE_WRITE_OK,
    SAVE_WRITE_PREMATURE_EXIT,
    SAVE_WRITE_MALFORMED,
    SAVE_WRITE_MISSING
} SaveWriteStatus;

SaveReadStatus readSave(const char* file);
SaveWriteStatus writeSave(const char* file);

#ifdef __cplusplus
}
#endif
