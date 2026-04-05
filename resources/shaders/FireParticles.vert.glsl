/* Author: BAIRAC MIHAI */

#version 450
in vec2 a_quadPos; // (-1,-1) .. (1,1)

struct Particle
{
    vec4 pos_age;   // xyz = position, w = age
    vec4 vel_life;  // xyz = velocity, w = lifetime
    vec4 params;    // x = size, y = temperature, z = seed, w = unused
};

layout(std430, binding = 0) buffer Particles
{
    Particle particles[];
};

uniform mat4 u_view;
uniform mat4 u_proj;

out vec2 v_uv;
out float v_temp;
out float v_age;

void main()
{
    int id = gl_InstanceID.x; // id of the current instance (crr sprite as we use instanced rendering)
    if (id >= particles.length()) return;

    Particle P = particles[id];

    // genberate particle frame so that the particle bilboard always faces the camera
    vec3 right = vec3(u_view[0][0], u_view[1][0], u_view[2][0]);
    vec3 up    = vec3(u_view[0][1], u_view[1][1], u_view[2][1]);

    // initial particle params: age, size, pos
    float age01 = clamp(P.pos_age.w / P.vel_life.w, 0.0, 1.0);
    float size  = P.params.x * smoothstep(0.0, 0.2, age01) * smoothstep(1.0, 0.7, age01);

    vec3 worldPos = P.pos_age.xyz + (right * a_quadPos.x + up * a_quadPos.y) * size;

    v_uv   = a_quadPos * 0.5 + 0.5; // [-1, 1] -> [0, 1]
    v_temp = P.params.y;
    v_age  = age01;

    gl_Position = u_proj * u_view * vec4(worldPos, 1.0);
}
