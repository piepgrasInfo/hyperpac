#version 330
layout (location = 0) in vec3 position;
layout (location = 1) in vec2 vertTexCoord;
layout (location = 2) in vec3 normal;
layout (location = 3) in vec4 color_in;

uniform mat4 worldtf;
uniform mat4 worldviewtf;
uniform mat4 projectiontf;

out vec2 fragTexCoord;
out vec3 normal0;
out vec4 fragPos;
out vec4 fragColor;

void main() {

    fragTexCoord = vertTexCoord;

    normal0 = (worldtf * vec4(normal, 0.0)).xyz;
    fragPos = worldviewtf * vec4(position, 1.0);
    gl_Position = projectiontf * fragPos;
    fragColor = color_in;
}
