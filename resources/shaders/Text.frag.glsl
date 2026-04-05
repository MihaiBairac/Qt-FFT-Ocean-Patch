/* Author: BAIRAC MIHAI */

#version 450

uniform sampler2D u_GlyphAtlasSampler;
uniform vec3 u_Colour;

in vec2 v_uv;
out vec4 fragColor;


void main (void)
{
	// const float c_buffer = 0.5f;
	// const float c_gamma = 0.01f;
	// const vec3 c_colour = vec3(1.0f, 1.0f, 1.0f); // white

	// float buf_in = c_buffer - c_gamma;
	// float buf_out = c_buffer + c_gamma;

	// float dist = texture(u_GlyphAtlasSampler, v_uv).r;
	// float alpha = smoothstep(buf_in, buf_out, dist);
	// fragColor = vec4(c_colour, alpha);

	vec4 colour = vec4(u_Colour, 1.0f);
	fragColor = texture(u_GlyphAtlasSampler, v_uv) * colour;
}
