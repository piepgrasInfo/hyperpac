#version 330

layout(location = 0) in vec3 position;

uniform mat4 tf_DepthMVP;

void main(){

    gl_Position = tf_DepthMVP * vec4(position, 1.0);
}
