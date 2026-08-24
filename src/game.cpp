#include "game.h"

#include "core/engine.h"
#include "core/graphics/texture.h"

#include <iostream>

// should now have access to all GameCmd

Entity* player;

void handleInput(GameCmd* input) {
    switch(*input) {
        case ENTITY_MOVE_FORWARD:
            std::cout << "Moving Forward\n";
            if (player) moveEntity(player, 0.0f, 5.0f, 0.0f);
            break;
        case ENTITY_MOVE_LEFT:
            std::cout << "Moving Left\n";
            if (player) moveEntity(player, -5.0f, 0.0f, 0.0f);
            break;
        case ENTITY_MOVE_RIGHT:
            std::cout << "Moving Right\n";
            if (player) moveEntity(player, 5.0f, 0.0f, 0.0f);
            break;
        case ENTITY_MOVE_BACKWARD:
            std::cout << "Moving Backward\n";
            if (player) moveEntity(player, 0.0f, -5.0f, 0.0f);
            break;
        case ENTITY_RUN:
            break;
        case UI_PROGRESS:
            break;
        case UI_ESCAPE:
            break;
        case UI_OPEN:
            break;
        case SHORTCUT_BAG_OPEN:
            break;
        case SHORTCUT_MAP_OPEN:
            break;
        case SHORTCUT_PKMN_OPEN:
            break;
        case ACTIVATE_DEBUG_OVERLAY:
            break;
        case GAME_CAPTURE_SCREEN:
            break;
    }
}

void gameUpdate(void) {
    engineProcessCmds(handleInput);
}

void initGame() {

    player = createEntity(1, loadTexture("eevee.png"), {100, 100, 0});
    //entity.pos;
    //loadScreen(MENU_MAIN);
}

void gameCleanup() {

    destroyEntity(player);
    destroyAllTextures();

}
