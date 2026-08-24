#pragma once

#include <cstdint>

#include "../graphics/texture.h"

typedef struct Entity {
    uint32_t id;
    const char* name;

    int textureIndex; // specifically, its index in the renderer's textures array
    glm::vec3 position;
    glm::vec3 scale;
    // float rotation; /* IMPLEMENT */

    /* animation info */
    int currentFrame;
    int frameCount;
    float frameTime;

    /* game metadata */
    void* gameData;
} Entity;

/* init/cleanup funcs */
Entity* createEntity(uint32_t id, const int& textureIndex, glm::vec3 pos);
void destroyEntity(Entity* entity);

/* transformation funcs */
void scaleEntity(Entity* entity, float factor);
void moveEntity(Entity* entity, float dx, float dy, float dz);
void setEntityPosition(Entity* entity, float x, float y, float z);
void setEntityScale(Entity* entity, float sx, float sy, float sz);
