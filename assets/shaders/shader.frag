#version 460

#define MAX_TEXTURES 128

layout(binding = 2) uniform sampler texSampler;
layout(binding = 3) uniform texture2D textureArray[MAX_TEXTURES];

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) flat in int fragTextureIndex;
layout(location = 0) out vec4 outColor;

void main() {
    vec4 color = texture(sampler2D(textureArray[fragTextureIndex], texSampler), fragTexCoord);
    outColor = color;
}
