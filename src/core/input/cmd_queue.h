#pragma once

#include "input_handler.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void initCmdQueue();
bool enqueueCmd(const GameCmd* cmd);
void engineProcessCmds(void (*callback)(GameCmd* cmd));

#ifdef __cplusplus
}
#endif
