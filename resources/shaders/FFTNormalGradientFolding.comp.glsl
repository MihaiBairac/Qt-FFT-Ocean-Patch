/* Author: BAIRAC MIHAI

The gradient and Jacobian computation is based on the nVidia Direct3D SDK11 OceanCS sample code
Code: https://developer.nvidia.com/dx11-samples
License: download the package and check the License.pdf file

*/

#version 440
layout (binding = 0, rgba16f) uniform image2DArray u_imageFFTIn; 
layout (binding = 1, rgba16f) uniform image2D u_imageFFTOut;

layout (local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

uniform int u_FFTSize;
uniform float u_ChoppyScale;
uniform float u_CoverageFactor;


vec3 loadData (ivec2 Pos)
{
	ivec2 Cpos = clamp(Pos, 0, u_FFTSize - 1);

	return imageLoad(u_imageFFTIn, ivec3(Cpos, 0)).xyz;
}

void storeData (ivec2 StorePos, vec3 Data)
{
	imageStore(u_imageFFTOut, StorePos, vec4(Data, 0.0f));
}

vec3 computeGradientJacobian (ivec2 StorePos)
{
	// Sample neighbour texels
	const int Offset = 1;

	ivec2 Left = ivec2(StorePos.x - Offset, StorePos.y);
	ivec2 Right = ivec2(StorePos.x + Offset, StorePos.y);
	ivec2 Back = ivec2(StorePos.x, StorePos.y - Offset);
	ivec2 Front = ivec2(StorePos.x, StorePos.y + Offset);

	vec3 Displace_left = loadData(Left);
	vec3 Displace_right = loadData(Right);
	vec3 Displace_back = loadData(Back);
	vec3 Displace_front = loadData(Front);
	
	// Do not store the actual normal value. Using gradient instead, which preserves two differential values.
	vec2 Gradient = vec2(-(Displace_right.y - Displace_left.y), -(Displace_front.y - Displace_back.y));

	// Ecuation (30) from Jerry Tessendorf's paper

	// Calculate Jacobian correlation from the partial differential of height field
	vec2 Dx = (Displace_right.xz - Displace_left.xz) * u_ChoppyScale;
	vec2 Dz = (Displace_front.xz - Displace_back.xz) * u_ChoppyScale;
	float J = (1.0f + Dx.x) * (1.0f + Dz.y) - Dx.y * Dz.x;

	return vec3(Gradient, J);
}

float computeFoldFactor (float J)
{
	// Practical subsurface scale calculation: max[0, (1 - J) + Amplitude * (2 * Coverage - 1)].
	//float fold = max(0.0f, (1.0f - J) + wave_amplitude * (2.0f * coverage - 1.0f));

	// if coverage is smaller than 1.0f then it's bigger, if it's bigger than 1.0f, it's smaller
	float Fold = max(0.0f, 1.0f - J * u_CoverageFactor);

	return Fold;
}

void main (void)
{
	ivec2 StorePos = ivec2(gl_GlobalInvocationID);

	vec3 Gradient_J = computeGradientJacobian(StorePos);

	float Fold = computeFoldFactor(Gradient_J.z);

	// store computed data
	storeData(StorePos, vec3(Gradient_J.xy, Fold));
}	
