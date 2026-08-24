#include "camera.h"

/* NOTE: glm::cross() calculates the cross product of two vectors
 * A cross product is an operation that takes two vectors in 3D space
 * & returns a vector perpendicular to both of the input vectors.
 * In other words, the result is the normal to the planes containing inputs a & b
 */

// Initial camera vals: yaw = 0 rad, pitch = 1/4 * PI rad

Camera* createCamera() {
    Camera* camera = new Camera();

    camera->position = glm::vec3(0.0f, 0.0f, 0.1f);
    camera->target = glm::vec3(0.0f, 0.0f, 0.0f);
    camera->direction = glm::normalize(camera->position - camera->target);
    camera->right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), camera->direction));
    camera->up = glm::cross(camera->direction, camera->right);
    camera->pitch = glm::radians(45.0f);
    camera->yaw = glm::radians(0.0f);

    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));


    return camera;
}


/* obtaining x, y & z coords based on pitch & yaw is a simple matter of vector components
 * yaw splits into components x (horizontal component) & z (vertical component)
 * pitch splits into components x/z (horizontal component) & y (vertical component)
 */

void setCameraPosition(float x, float y, float z) {

}

void moveCamera(float dx, float dy, float dz) {

}
