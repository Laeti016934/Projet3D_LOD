#version 430 core

layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;

// Entrée : le modèle original
layout(std430, binding = 0) readonly buffer SourcePositions {
    vec4 sourcePositions[];
};

layout(std430, binding = 1) readonly buffer SourceNormals {
    vec4 sourceNormals[];
};

// Sortie : toutes les copies du modèle sont mises bout à bout
layout(std430, binding = 2) writeonly buffer DuplicatedPositions {
    vec4 duplicatedPositions[];
};

layout(std430, binding = 3) writeonly buffer DuplicatedNormals {
    vec4 duplicatedNormals[];
};

uniform uint u_vertexCount;
uniform uint u_copyCount;
uniform float u_scale;
uniform vec3 u_offset;

void main()
{
    uint invocation = gl_GlobalInvocationID.x;

    // Chaque invocation écrit une seule copie d'un seul sommet.
    if (invocation >= u_vertexCount * u_copyCount)
        return;

    uint copyIndex = invocation / u_vertexCount;
    uint vertexIndex = invocation - copyIndex * u_vertexCount;

    vec3 position = sourcePositions[vertexIndex].xyz;
    vec3 normal = sourceNormals[vertexIndex].xyz;

    // Les copies sont agrandies/réduites puis décalées régulièrement.
    vec3 translatedPosition = position * u_scale + u_offset * float(copyIndex);

    duplicatedPositions[invocation] = vec4(translatedPosition, 1.0);
    duplicatedNormals[invocation] = vec4(normal, 0.0);
}

