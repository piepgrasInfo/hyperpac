#version 330
in vec4 Color;
in float color_id;
out vec4 FragColor;
void main()
{
    if(color_id == 1.0)
        FragColor = vec4(1.0, 0.0, 0.0, 1.0);
    else if(color_id == 2.0)
        FragColor = vec4(0.0, 1.0, 0.0, 1.0);
    else if(color_id == 3.0)
        FragColor = vec4(0.0, 0.0, 1.0, 1.0);
    else
        FragColor = vec4(1.0, 1.0, 1.0, 1.0);
    //FragColor = vec4(1.0, 0.0,0.0,1.0);
}
