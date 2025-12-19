/* Author: BAIRAC MIHAI */

#version 440

// Matrices
uniform mat4 u_ProjMatrix;

in vec4 a_GlyphData; //xy - position, zw - uv tex coords
out vec2 v_uv;

void main (void)
{
	v_uv = a_GlyphData.zw;

	gl_Position = u_ProjMatrix * vec4(a_GlyphData.xy, 0.0f, 1.0f);
}
