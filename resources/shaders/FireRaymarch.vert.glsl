/* Author: BAIRAC MIHAI */

#version 450

layout(location = 0) in vec3 a_volumePos;

uniform mat4 u_MVP;
out vec3 vPos;

void main()
{
    vPos = a_volumePos;
    gl_Position = u_MVP * vec4(a_volumePos, 1.0);
}
