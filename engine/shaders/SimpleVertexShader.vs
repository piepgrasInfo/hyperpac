#version 330
layout (location = 0) in vec3 Position;
layout (location = 1) in float inColor;
uniform vec4 gColor;
out vec4 Color;
out float color_id;

void main()
{
    gl_Position = vec4(0.5 * Position.x, 0.5 * Position.y, Position.z, 1.0);
    //Color = vec4(inColor, 1.0);
    color_id = inColor;
}
