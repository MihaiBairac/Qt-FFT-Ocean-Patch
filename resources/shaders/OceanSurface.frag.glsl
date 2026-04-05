/* Author: BAIRAC MIHAI

The sub surface scattering shader code is based on the nVidia Direct3D SDK11 Island11 sample code
Code: https://developer.nvidia.com/dx11-samples
License: download the package and check the License.pdf file

The perlin noise sampling algorithm is based on the nVidia Direct3D SDK11 OceanCS sample code
Code: https://developer.nvidia.com/dx11-samples
License: download the package and check the License.pdf file

*/

#version 450
uniform float u_HDRExposure;
uniform float u_CrrTime;

uniform sampler2D u_ReflectionMap;
uniform sampler2D u_RefractionMap;
uniform float u_ReflectionDistortFactor;
uniform float u_RefractionDistortFactor;

uniform vec3 u_WaterColor;
uniform vec3 u_WaterRefrColor;
uniform vec3 u_UnderWaterColor;

uniform float u_MaxFadeAltitude;

uniform vec3 u_CameraPosition;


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


struct WavesFoamData 
{
	sampler2D Map;
	float ScaleFactor;
};
uniform WavesFoamData u_WavesFoamData;

struct WavesSSSData 
{
	vec3 Color;
	float Scale;
	float Power;
	float WaveHeightScale;
	float MaxAllowedValue;
};
uniform WavesSSSData u_WavesSSSData;

// Sun data
struct SunData
{
	float Shininess;
	float Strength;
	vec3 Direction;
};
uniform SunData u_SunData;


/// Interpolated inputs across mesh
in vec2 v_UV;
in vec3 v_WorldDispPos;

out vec4 fragColor;

vec3 computeNormal()
{
	//vec2 GradientSlopes = texture(u_FFTOceanPatchData.NormalGradientFoldingMap, v_UV).xy;
	//vec3 NormalDir = normalize(vec3(GradientSlopes.x, 1.0f, GradientSlopes.y));

	vec2 FftSlopes = texture(u_FFTOceanPatchData.FFTWaveDataMap, vec3(v_UV, 1)).xy;
	vec3 NormalDir = normalize(vec3(FftSlopes.x, 1.0f, FftSlopes.y));

	return NormalDir;
}

float computeFresnelFactor(vec3 NormalDir, vec3 ViewDir)
{
	// Fresnel approximation - via the Schlick's formula for reflectance
	const float R = (1.2f - 1.0f)/(1.2f + 1.0f);
	float FresnelFactor = max(0.0f, min(1.0f, R + (1.0f - R) * pow(1.0f - dot(NormalDir, ViewDir), 5.0f)));

	return FresnelFactor;
}

vec3 computeWavesFoamEffect()
{
	vec3 FoamComponent = vec3(0.0f);

	float Fold = texture(u_FFTOceanPatchData.NormalGradientFoldingMap, v_UV).z;
	vec3 FoamColor = texture(u_WavesFoamData.Map, v_UV * u_WavesFoamData.ScaleFactor).rgb;

	FoamComponent = FoamColor * Fold;

	return FoamComponent;
}

vec3 computeSubSurfaceScatteringEffect(vec3 NormalDir, vec3 LightDir, vec3 ViewDir)
{
	vec3 ScatterComponent = vec3(0.0f);

	if (LightDir.y > 0)
	{
		vec3 IncidentDir = - ViewDir;

		//// add sub surface scattering effect

		// simulating scattering/double refraction: light hits the side of wave, travels some distance in water, and leaves wave on the other side
		// it's difficult to do it physically correct without photon mapping/ray tracing, so using simple but plausible emulation below

		// only the crests of water waves generate double refracted light
		float ScatterFactor = u_WavesSSSData.Scale * max(0.0f, v_WorldDispPos.y * u_WavesSSSData.WaveHeightScale) *

		// the waves that lie between camera and light projection on water plane generate maximal amount of double refracted light 
		pow(max(0.0f, dot(LightDir, IncidentDir)), u_WavesSSSData.Power) *
	
		// the slopes of waves that are oriented back to light generate maximal amount of double refracted light 
		pow(max(0.0f, 1.0f - dot(LightDir, NormalDir)), u_WavesSSSData.Power) *

		// the scattered light is best seen if observing direction is normal to slope surface
		max(0.0f, dot(ViewDir, NormalDir));


		// water crests gather more light than lobes, so more light is scattered under the crests
		//ScatterFactor += max(0.0f, v_WorldDispPos.y *u_WavesSSSData.WaveHeightScale) *
		// the scattered light is best seen if observing direction is normal to slope surface
		//max(0.0f, dot(ViewDir, NormalDir));

		ScatterComponent = clamp(ScatterFactor, 0.0f, u_WavesSSSData.MaxAllowedValue) * u_WavesSSSData.Color * u_WaterColor;
	}

	return ScatterComponent;
}

vec3 computeReflectedSunRadiance (vec3 LightDir, vec3 ViewDir, vec3 NormalDir)
{
	vec3 ReflSunComponent = vec3(0.0f);

	// phong specular - looks ok
//	vec3 Refl = reflect(- LightDir, NormalDir);
//	float CosSpec = pow(max(dot(ViewDir, Refl), 0.0), u_SunData.Shininess);

	// blinn-phong specular - looks better
	vec3 HalfwayDir = normalize(LightDir + ViewDir);
	float CosSpec = pow(max(dot(NormalDir, HalfwayDir), 0.0), u_SunData.Shininess);

	//float X = LightDir.y;
	//float Y = max(1.0f - 0.07f / X, 0.0f);
	//vec3 SunColor = vec3(1.0f, Y + 0.3f, Y * Y); //mostly white to orange at the end
	//const vec3 SunColor = vec3(1.2, 0.8, 0.6);
	const vec3 SunColor = vec3(1.2, 0.8, 0.6) * 2.0;

	ReflSunComponent += SunColor * CosSpec;


	return ReflSunComponent;
}

// Exposure tone mapping + gamma correction
vec3 hdr (vec3 L)
{
    L = L * u_HDRExposure;
    L.r = L.r < 1.413f ? pow(L.r * 0.38317f, 1.0f / 2.2f) : 1.0f - exp(-L.r);
    L.g = L.g < 1.413f ? pow(L.g * 0.38317f, 1.0f / 2.2f) : 1.0f - exp(-L.g);
    L.b = L.b < 1.413f ? pow(L.b * 0.38317f, 1.0f / 2.2f) : 1.0f - exp(-L.b);

    return L;
}

void main (void)
{
	vec3 ViewDir = normalize(u_CameraPosition - v_WorldDispPos); // from pixel to camera

	// sun is considered a directional light source
	vec3 LightDir = normalize(u_SunData.Direction);
	vec3 NormalDir = computeNormal();

	float FresnelFactor = computeFresnelFactor(NormalDir, ViewDir);
	vec3 FinalColor = mix(u_WaterRefrColor, u_WaterColor, FresnelFactor);

	FinalColor += computeWavesFoamEffect();
	FinalColor += computeSubSurfaceScatteringEffect(NormalDir, LightDir, ViewDir);
	FinalColor += computeReflectedSunRadiance(LightDir, ViewDir, NormalDir);
	FinalColor = hdr(FinalColor);

	fragColor = vec4(FinalColor, 1.0f);
}
