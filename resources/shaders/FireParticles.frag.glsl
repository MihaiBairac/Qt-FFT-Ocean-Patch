/* Author: BAIRAC MIHAI */

#version 450

in vec2 v_uv;
in float v_temp;
in float v_age;

out vec4 fragColor;

uniform float u_time;
uniform vec3 u_colour;

// Simple FBM noise
float noise(vec2 p)
{
    return sin(p.x) * sin(p.y);
}

float random(vec2 st)
{
    return fract(sin(dot(st.xy,
            vec2(12.9898,78.233))) * 43758.5453123);
}

// // Based on Morgan McGuire @morgan3d
// // https://www.shadertoy.com/view/4dS3Wd
float noise_random(vec2 st)
{
    vec2 i = floor(st);
    vec2 f = fract(st);

    // Four corners in 2D of a tile
    float a = random(i);
    float b = random(i + vec2(1.0, 0.0));
    float c = random(i + vec2(0.0, 1.0));
    float d = random(i + vec2(1.0, 1.0));

    vec2 u = f * f * (3.0 - 2.0 * f);

    return mix(a, b, u.x) +
            (c - a) * u.y * (1.0 - u.x) +
            (d - b) * u.x * u.y;
}


float fbm (vec2 p)
{
    float v = 0.0; // final value
    float a = 0.5; // amplitude
    const int c_o = 3; // actaves

    for (int i = 0; i < c_o; i++)
    {
        v += a * noise(p);
        //v += a * noise_random(p);
        p *= 2.0;
        a *= 0.5;
    }
    return v * 0.5 + 0.5;
}


// Radial falloff
float sphere(vec2 p)
{
    return exp(-dot(p,p) * 3.0);
}

vec3 fireColor(float t)
{
    return mix(
        vec3(0.05, 0.0, 0.0),          // deep red
        mix(
            vec3(1.0, 0.3, 0.0),       // orange
            vec3(1.0, 1.0, 0.9),       // white-hot
            smoothstep(0.6, 1.0, t)
        ),
        smoothstep(0.0, 0.8, t)
    );
}

void main()
{
    vec2 p = v_uv * 2.0 - 1.0; // [0, 1] -> [-1, 1]
    float n = fbm(p * 1.5 + vec2(0.0, u_time * 0.25f));// * 2.5; // steady fire effect
    //float n = fbm(p + vec2(u_time * 0.05, u_time * 0.1));// * 2.5; // varying flame effect

    float density = smoothstep(1.0, 0.2, length(p)) * smoothstep(1.0, 0.0, v_age) * n;
    //float density = sphere(p) * smoothstep(1.0, 0.0, v_age) * n;
    if (density < 0.001) discard;

    //vec3 f_color = fireColor(v_temp * 0.5) * density;// * 1.8;
    vec3 f_color = fireColor(v_temp * density);

    float smoke = smoothstep(0.5, 0.3, v_temp);
    vec3 finalColor = mix(f_color, vec3(0.1), smoke);

    fragColor = vec4(finalColor, density);
}
