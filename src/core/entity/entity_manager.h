#pragma once

#include "entity.h"

#include <vector>
#include <cstdint>

void registerEntity(Entity* entity);
void unregisterEntity(Entity* entity);

const std::vector<Entity*>& getAllEntities();
uint32_t getEntityCount();

void clearEntities();
