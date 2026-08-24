#version 450

layout(binding = 0) uniform PerFrameUBO {
    mat4 proj;
    mat4 view;
} ubo;

layout(binding = 1) uniform PerSpriteUBO {
    mat4 model;
} spriteData[];

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in uint inTextureIndex;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) flat out uint fragTextureIndex;

void main() {
    gl_Position = ubo.proj * ubo.view * spriteData[0].model * vec4(inPosition, 0.0, 1.0);
    fragTexCoord = inTexCoord;
    fragTextureIndex = inTextureIndex;
}
