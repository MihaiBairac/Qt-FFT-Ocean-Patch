/* Author: BAIRAC MIHAI

*/

#version 440

// Matrices
uniform mat4 u_WorldToClipMatrix;

uniform vec3 u_CameraPosition;

uniform float u_CrrTime;

// FFT Ocean Patch data
struct FFTOceanPatchData 
{
	sampler2DArray FFTWaveDataMap;
	sampler2D NormalGradientFoldingMap;

	float PatchSize;
	float WaveAmplitude;
	float WindSpeed;
	float WindSpeedMixLimit;
	float ChoppyScale;
};
uniform FFTOceanPatchData u_FFTOceanPatchData;

in vec3 a_position;
in vec2 a_uv;

out vec2 v_UV;
out vec3 v_WorldDispPos;


void main (void)
{
	vec3 WorldPos = a_position;
	vec2 UV = a_uv;

	vec3 FftDisp = texture(u_FFTOceanPatchData.FFTWaveDataMap, vec3(UV, 0)).xyz;

	v_UV = UV;
	v_WorldDispPos = WorldPos + FftDisp;

	gl_PointSize = 1.0f;
	gl_Position = u_WorldToClipMatrix * vec4(v_WorldDispPos, 1.0f);
}
