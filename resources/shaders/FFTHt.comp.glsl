/* Author: BAIRAC MIHAI */

#version 440
layout (binding = 0, rgba16f) uniform image2D u_imageIn; // H0
layout (binding = 1, rgba16f) uniform image2DArray u_imageOut; //Ht

layout (local_size_x = 1, local_size_y = 1, local_size_z = 1) in;


uniform float u_FFTSize;
uniform float u_PatchSize;
uniform float u_Time;

const float PI = 3.141592657f;

vec2 complex_mult_complex (vec2 C1, vec2 C2)
{
	// (x, yi) * (u, vi) = (xu - yv), (xv + yu)i

	return vec2(C1.x * C2.x - C1.y * C2.y, C1.x * C2.y + C1.y * C2.x);
}

vec2 calcHt (vec2 S0, vec2 S0C, float Omega)
{
	float Sn = sin(Omega * u_Time);
	float Cs = cos(Omega * u_Time);

	vec2 Ht = complex_mult_complex(S0, vec2(Cs, Sn)) + complex_mult_complex(S0C, vec2(Cs, - Sn));

	return Ht;
}

vec4 calcHtDxDz (vec2 Ht, vec2 K, float Inv_K)
{
	vec4 Ht_dxdz;
	Ht_dxdz.xy = complex_mult_complex(Ht, vec2(0.0f, - K.x * Inv_K));
	Ht_dxdz.zw = complex_mult_complex(Ht, vec2(0.0f, - K.y * Inv_K));

	return Ht_dxdz;
}

vec4 calcHtSxSz (vec2 Ht, vec2 K)
{
	vec4 Ht_sxsz;
	Ht_sxsz.xy = complex_mult_complex(Ht, vec2(0.0f, K.x));
	Ht_sxsz.zw = complex_mult_complex(Ht, vec2(0.0f, K.y));

	return Ht_sxsz;
}

void main (void)
{
	// NOTE! imageLoad() and imageStore() coord are integer values above 0 
	ivec2 StorePos = ivec2(gl_GlobalInvocationID);
	ivec2 StorePos_neg = ivec2(u_FFTSize - 1 - StorePos.x, u_FFTSize - 1 - StorePos.y);

	vec2 H0 = imageLoad(u_imageIn, StorePos).xy;
	vec2 ConH0 = imageLoad(u_imageIn, StorePos_neg).xy;
	float Omega = imageLoad(u_imageIn, StorePos).z;

	vec2 Index = vec2(gl_GlobalInvocationID);
	vec2 K = PI * (2.0f * Index - u_FFTSize) / u_PatchSize;

	float LenK = length(K);
	float Inv_k = (LenK == 0.0f ? 0.0f : 1.0f / LenK);

	vec2 Ht = calcHt(H0, ConH0, Omega);

	vec4 StoreData;

	/////// store computed data ///////
	// DY
	StoreData.xy = Ht;
	imageStore(u_imageOut, ivec3(StorePos, 0), StoreData);

	// DX, DZ
	StoreData = calcHtDxDz(Ht, K, Inv_k);
	imageStore(u_imageOut, ivec3(StorePos, 1), StoreData);

	// SX, SZ
	StoreData = calcHtSxSz(Ht, K);
	imageStore(u_imageOut, ivec3(StorePos, 2), StoreData);
}	
