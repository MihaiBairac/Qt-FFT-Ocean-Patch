/* Author: BAIRAC MIHAI

Compute shader FFT code based on https://github.com/McNopper/OpenGL/tree/master/Example41 glsl code
License: GNU LESSER GENERAL PUBLIC LICENSE

*/

#version 440

#define FFT_SIZE 512 //256

layout (binding = 0, rgba16f) uniform image2DArray u_imageFFTIn; 
layout (binding = 1, rgba16f) uniform image2DArray u_imageFFTOut;

layout (binding = 2, r16f) uniform image1D u_imageIndices; 
layout (binding = 3, rg16f) uniform image2D u_imageWeights; 

// FFT_SIZE is added from C++ - via a simulated preprocessor

// Local size is FFT_SIZE/2. Processing two fields per invocation.
layout (local_size_x = FFT_SIZE/2, local_size_y = 1, local_size_z = 1) in;

// Faster, when stored in shared memory compared to global memory.
// we have 3 layers: DY, DXDZ and SXSZ
shared vec4 SharedStore[3][FFT_SIZE];

uniform int u_Steps;


vec2 complex_mult_complex (vec2 C1, vec2 C2)
{
	// (x, yi) * (u, vi) = (xu - yv), (xv + yu)i

	return vec2(C1.x * C2.x - C1.y * C2.y, C1.x * C2.y + C1.y * C2.x);
}

void loadData (ivec2 StoreIndex, ivec2 LeftLoadPos, ivec2 RightLoadPos, int Layer)
{
	SharedStore[Layer][StoreIndex.x] = imageLoad(u_imageFFTIn, ivec3(LeftLoadPos, Layer));
	SharedStore[Layer][StoreIndex.y] = imageLoad(u_imageFFTIn, ivec3(RightLoadPos, Layer));
}

void storeData (ivec2 LeftStorePos, ivec2 RightStorePos, int Layer, vec3 LeftData, vec3 RightData)
{
	imageStore(u_imageFFTOut, ivec3(LeftStorePos, Layer), vec4(LeftData, 0.0f));
	imageStore(u_imageFFTOut, ivec3(RightStorePos, Layer), vec4(RightData, 0.0f));
}

void computeIFFT (ivec2 Index, vec2 Weight, int Layer)
{
	vec2 LeftValue = SharedStore[Layer][Index.x].xy;
	vec2 RightValue = SharedStore[Layer][Index.y].xy;

	vec2 Mult = complex_mult_complex(Weight, RightValue);
		
	vec2 Add = LeftValue + Mult;
	vec2 Sub = LeftValue - Mult;

	SharedStore[Layer][Index.x] = vec4(Add, 0.0f, 0.0f);
	SharedStore[Layer][Index.y] = vec4(Sub, 0.0, 0.0f);
}

void compute2IFFT (ivec2 Index, vec2 Weight, int Layer)
{
	vec4 LeftValue = SharedStore[Layer][Index.x];
	vec4 RightValue = SharedStore[Layer][Index.y];

	vec4 Mult;
	Mult.xy = complex_mult_complex(Weight, RightValue.xy);
	Mult.zw = complex_mult_complex(Weight, RightValue.zw);
		
	vec4 Add = LeftValue + Mult;
	vec4 Sub = LeftValue - Mult;

	SharedStore[Layer][Index.x] = Add;
	SharedStore[Layer][Index.y] = Sub;
}

void main (void)
{
	ivec2 Index = ivec2(gl_GlobalInvocationID);
	ivec2 StoreIndex = ivec2(2 * Index.x, 2 * Index.x + 1);

	// Load the swizzled indices
	ivec2 LoadIndex;
	LoadIndex.x = int(imageLoad(u_imageIndices, StoreIndex.x).x);
	LoadIndex.y = int(imageLoad(u_imageIndices, StoreIndex.y).x);

	ivec2 LeftLoadPos = ivec2(Index.y, LoadIndex.x);
	ivec2 RightLoadPos = ivec2(Index.y, LoadIndex.y);

	ivec2 LeftStorePos = ivec2(Index.y, StoreIndex.x);
	ivec2 RightStorePos = ivec2(Index.y, StoreIndex.y);

	// Copy and swizzle values for butterfly algortihm into the shared memory.
	loadData(StoreIndex, LeftLoadPos, RightLoadPos, 0);
	loadData(StoreIndex, LeftLoadPos, RightLoadPos, 1);
	loadData(StoreIndex, LeftLoadPos, RightLoadPos, 2);

	// Make sure that all values are stored and visible after the barrier. 
	memoryBarrierShared();
	barrier();

	int CurrentButterfly = 0;
	int CurrentSection = Index.x;
	int NumberButterfliesInSection = 1;

	// Performing needed FFT steps per either row or column.
	for (int CurcrentStep = 0; CurcrentStep < u_Steps; ++CurcrentStep)
	{	
		ivec2 LocalIndex;
		LocalIndex.x = CurrentButterfly + CurrentSection * NumberButterfliesInSection * 2;
		LocalIndex.y = LocalIndex.x + NumberButterfliesInSection;

		// "Butterfly" math.
		
		// load weight
		ivec2 UV = ivec2(LocalIndex.x, CurcrentStep);
		vec2 Weight = imageLoad(u_imageWeights, UV).xy;

		computeIFFT(LocalIndex, Weight, 0);
		compute2IFFT(LocalIndex, Weight, 1);
		compute2IFFT(LocalIndex, Weight, 2);

		// Make sure, that values are written.		
		memoryBarrierShared();

		// Change parameters for butterfly and section index calculation.		
		CurrentSection /= 2;
		NumberButterfliesInSection *= 2;
		CurrentButterfly = Index.x % NumberButterfliesInSection;

		// Make sure, that all shaders are at the same stage, as now indices are changed.
		barrier();
	}

	// sign correction
	if ((Index.y + StoreIndex.x) % 2 == 1)
	//if ((LeftStorePos.x + LeftStorePos.y) % 2 == 0)
	{
		SharedStore[0][StoreIndex.x] *= -1.0f;
		SharedStore[1][StoreIndex.x] *= -1.0f;
		SharedStore[2][StoreIndex.x] *= -1.0f;
	}

	if ((Index.y + StoreIndex.y) % 2 == 1)
	//if ((RightStorePos.x + RightStorePos.y) % 2 == 0)
	{
		SharedStore[0][StoreIndex.y] *= -1.0f;
		SharedStore[1][StoreIndex.y] *= -1.0f;
		SharedStore[2][StoreIndex.y] *= -1.0f;
	}
		
	// Make sure, that values are written.
	memoryBarrierShared();

	///// Aggregate final data and store it /////
	// Displacement
	vec3 LeftDisplacement = vec3(- SharedStore[1][StoreIndex.x].x, SharedStore[0][StoreIndex.x].x, - SharedStore[1][StoreIndex.x].z);
	vec3 RightDisplacement = vec3(- SharedStore[1][StoreIndex.y].x, SharedStore[0][StoreIndex.y].x, - SharedStore[1][StoreIndex.y].z);


	storeData(LeftStorePos, RightStorePos, 0, LeftDisplacement, RightDisplacement);

	// Slopes
	vec3 LeftSlopes = vec3(- SharedStore[2][StoreIndex.x].x, - SharedStore[2][StoreIndex.x].z, 0.0f);
	vec3 RightSlopes = vec3(- SharedStore[2][StoreIndex.y].x, - SharedStore[2][StoreIndex.y].z, 0.0f);

	storeData(LeftStorePos, RightStorePos, 1, LeftSlopes, RightSlopes);
}	
