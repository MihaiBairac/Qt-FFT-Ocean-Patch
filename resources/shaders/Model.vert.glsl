/* Author: BAIRAC MIHAI */

#version 440

// Matrices
uniform mat4 u_ModelToClipMatrix;
uniform vec3 u_CameraPos;

in vec3 a_position;
in vec3 a_normal;
in vec2 a_uv;
out vec3 v_normal;
out vec2 v_uv;
out vec3 v_cameraPos;


void main (void)
{
	v_normal = a_normal;
	v_uv = a_uv;
	//v_color = a_color;

	// Lighting calculation in WorldSpace (WS)
	v_cameraPos = u_CameraPos - a_position; // camera pos and vertex pos, both are in world space

	gl_Position = u_ModelToClipMatrix * vec4(a_position, 1.0f);
}
