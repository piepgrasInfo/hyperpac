#version 330
layout (location = 0) in vec2 position;
layout (location = 1) in vec2 vertTexCoord;
uniform mat3 transformation;

out vec2 fragTexCoord;

void main() {
    fragTexCoord = vertTexCoord;  
    vec3 temp = transformation * vec3(position, 1.0);
    gl_Position = vec4(vec2(temp.xy), 0.0, 1.0);
    //gl_Position = vec4(vec2(position.xy), 0.0, 1.0);
}
