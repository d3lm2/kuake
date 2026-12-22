#version 450 core
#extension GL_EXT_nonuniform_qualifier : require

layout( set = 0, binding = 0 ) uniform sampler2D baseTextures[512]; // d_bspBindlessTextures
layout( set = 0, binding = 1 ) uniform sampler2D lightmapTexture;

layout( location = 0 ) in vec2 vTexCoord;
layout( location = 1 ) in vec2 vLmTexCoord;
layout( location = 2 ) in flat uint vTexIndex;

layout( location = 0 ) out vec4 FragColor;

void main() {
    // NOTE: normalize it to game value after all
    float ambient = 5.0f;
    vec4 brighter = vec4(ambient, ambient, ambient, 1.0);

    FragColor = texture( baseTextures[nonuniformEXT( vTexIndex )], vTexCoord ) * texture( lightmapTexture, vLmTexCoord ) * brighter;
}
