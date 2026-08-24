#include "common.h"

typedef struct Camera {
    glm::vec3 position;
    glm::vec3 target;
    glm::vec3 direction;
    glm::vec3 right;
    glm::vec3 up;
    float yaw;    /* Rotation around x-axis */
    float pitch;  /* Rotation around y-axis */
} Camera;


void setCameraPosition(float x, float y, float z);
void moveCamera(float dx, float dy, float dz);
