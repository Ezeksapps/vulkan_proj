#include "entity_manager.h"
#include <algorithm>

static std::vector<Entity*> entities;

void registerEntity(Entity* entity) { entities.push_back(entity); }

void unregisterEntity(Entity* entity) {
    std::vector<Entity*>::iterator it = std::find(entities.begin(), entities.end(), entity);
    if (it != entities.end()) entities.erase(it);
}

const std::vector<Entity*>& getAllEntities() { return entities; }

uint32_t getEntityCount() { return static_cast<uint32_t>(entities.size()); }

void clearEntities() {
    for (Entity* entity : entities) {
        destroyEntity(entity);
    }
    entities.clear();
}
