#include "entity.h"
#include "entity_manager.h"

/* --- INIT/CLEANUP FUNCS --- */

Entity* createEntity(uint32_t id, const int& textureIndex, glm::vec3 pos) {
    Entity* entity = new Entity();
    entity->id = id;
    entity->name = nullptr; /* optional field */
    entity->textureIndex = textureIndex;
    entity->position = pos;
    entity->scale = glm::vec3(1.0f, 1.0f, 1.0f);
    entity->currentFrame = 0;
    entity->frameCount = 0;
    entity->frameTime = 0.0f;
    entity->gameData = nullptr;

    registerEntity(entity);
    return entity;
}

void destroyEntity(Entity* entity) {
    if (entity) {
        // textures managed separately
        delete entity;
    }
}

/* --- TRANSFORMATION FUNCS --- */

void scaleEntity(Entity* entity, float factor) {
    entity->scale.x *= factor;
    entity->scale.y *= factor;
    entity->scale.z *= factor;
}

void moveEntity(Entity* entity, float dx, float dy, float dz) {
    entity->position.x += dx;
    entity->position.y += dy;
    entity->position.z += dz;
}

void setEntityPosition(Entity* entity, float x, float y, float z) {
    entity->position.x = x;
    entity->position.y = y;
    entity->position.z = z;
}

void setEntityScale(Entity* entity, float sx, float sy, float sz) {
    entity->scale.x = sx;
    entity->scale.y = sy;
    entity->scale.z = sz;
}
