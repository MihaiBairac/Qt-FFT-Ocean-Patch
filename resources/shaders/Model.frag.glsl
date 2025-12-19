/* Author: BAIRAC MIHAI */

#version 440

uniform vec3 u_lightDir;

in vec3 v_normal;
in vec2 v_uv;
in vec3 v_cameraPos;
out vec4 fragColor;


void main (void)
{
	// Lighting calculation in WorldSpace (WS)

	// computing directions for: normal, light, view, reflection vectors
	vec3 N = normalize(v_normal);
	vec3 V = normalize(v_cameraPos);
	vec3 L = normalize(u_lightDir);
	vec3 R = reflect(-L, N);

	float ambient = 0.2;
	float diffuse = max(dot(N, L), 0.0);
	float specular = pow(max(dot(R, V), 0.0), 10.0);
	vec3 lightColor = vec3(1.0f, 1.0f, 1.0f);
	vec3 colour = vec3(0.75f, 0.75f, 0.75f);

	vec3 finalColor = (ambient + diffuse) * lightColor * colour + specular * lightColor;
	//fragColor = vec4(0.0, 1.0, 0.0, 1.0); //debug
	fragColor = vec4(finalColor, 1.0f);

}
