#include "cmd_queue.h"
#include "input_handler.h"
#include "../fsio/fsioc.h"

#include <jansson/jansson.h>

#include <stdlib.h>
#include <string.h>

/* Will be handled differently based on platform */
static GameCmd* keyMap = NULL;

#if defined(__linux__) || defined(__win32)
const int MAX_KEYCODE = 348;
#endif

GameCmd getCmdFromStr(const char* str) {
    if (strcmp(str, "ENTITY_MOVE_FORWARD") == 0) return ENTITY_MOVE_FORWARD;
    if (strcmp(str, "ENTITY_MOVE_LEFT") == 0) return ENTITY_MOVE_LEFT;
    if (strcmp(str, "ENTITY_MOVE_RIGHT") == 0) return ENTITY_MOVE_RIGHT;
    if (strcmp(str, "ENTITY_MOVE_BACKWARD") == 0) return ENTITY_MOVE_BACKWARD;
    /* ... other commands ... */
    return CMD_NONE;
}

void initInputHandler() {
    char* keybindsJson = readConfig("input_config.json");


#if defined(__linux__) || defined(__win32)

    /* On desktop platforms, GLFW has the keys enumerated up to 348 (technically higher, but those aren't physically available keys)
     * Since memory is not really an issue on this platform, allocate memory for every key, so that they all initally map to CMD_NONE,
     * then populate only the key codes that actually have an action assigned to them in the keybinds JSON
     */

    keyMap = (GameCmd*)malloc(MAX_KEYCODE * sizeof(GameCmd));
    /* init all to CMD_NONE (0) */
    memset(keyMap, 0, MAX_KEYCODE * sizeof(GameCmd));

#endif
#ifdef __android__

    /* For android, there are no physical keys (well, there technically is the power + vol up/down, but I doubt anyone wants to control the game that way)
     * The engine will instead use a system where the game implements virtual buttons, which are assigned a unique number, starting from 0
     * For example, your D-pad could be keys 0, 1, 2 & 3, then you could have a B button (4), then an A button (5)
     * What numbers the buttons are assigned to doesn't matter at all, the point is, there is no pre-determined number of buttons, the game dev will create
     * their action buttons & enumerate them. Then, the number of each key is mapped to its respective game command.
     * Since, unlike GLFW, the number of key IDs will now always be equal to the number of actual usable buttons, CMD_NONE is now redundant, as there are no empty
     * slots
     */

    /* TODO: IMPLEMENT */

#endif

    json_t* root;
    json_error_t error;

    root = json_loads(keybindsJson, 0, &error);
    free(keybindsJson);

    size_t numKeys = json_object_size(root);
    const char* keyName;
    json_t* val;

    json_object_foreach(root, keyName, val) {

        /* Get key's int value */
        int keycode = json_integer_value(val);

        /* convert key to GameCmd enum */
        GameCmd cmd = getCmdFromStr(keyName);

        /* Populate key map */
        if (cmd != CMD_NONE && keycode < MAX_KEYCODE) {
            keyMap[keycode] = cmd;
        }
    }

    json_decref(root);

    initCmdQueue();

}

/* Recieve input keycode & enqueue */
void engineHandleInput(const int* keycode) {
    if (*keycode >= 0 && *keycode < MAX_KEYCODE) {
        GameCmd cmd = keyMap[*keycode];
        if (cmd != CMD_NONE) {
            enqueueCmd(&cmd);  // Add to event queue
        }
    }
}

void destroyInputHandler() {
    free(keyMap);
}


