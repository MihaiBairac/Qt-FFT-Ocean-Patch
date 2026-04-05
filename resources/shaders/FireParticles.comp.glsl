/* Author: BAIRAC MIHAI */

#version 450
//#version 450
layout(local_size_x = 512) in;

// binding = 0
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

uniform float u_dt;
uniform float u_time;
uniform vec3 u_emitterPos;

uint hash(uint x)
{
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}

float rand(inout uint seed)
{
    seed = hash(seed);
    return float(seed) / float(0xffffffffu);
}

// Simple curl-ish noise (cheap)
vec3 simpleNoise(vec3 pos)
{
    return vec3(
        sin(pos.y + u_time),
        sin(pos.z + u_time * 1.3),
        sin(pos.x + u_time * 0.7)
    );
}

vec3 multiOctaveSimpleNoise(vec3 p, float time, float temperature)
{
    vec3 simple = vec3(0.0);

    float amp = 1.0;
    float freq = 1.0;

    for (int i = 0; i < 3; i++)
    {
        vec3 offset = vec3(0.0, time * (0.2 + 0.3 * float(i)), 0.0);
        simple += simpleNoise(p * freq + offset) * amp;

        freq *= 2.0;
        amp  *= 0.5;
    }

    // Fire-specific shaping
    simple.y *= 0.3;                 // keep buoyancy dominant
    simple *= mix(0.5, 2.0, temperature);

    return normalize(simple);
}

///////// Real Curl Noise ///////////

vec4 permute(vec4 x)
{
    return mod(((x * 34.0) + 1.0) * x, 289.0);
}

vec4 taylorInvSqrt(vec4 r)
{
    return 1.79284291400159 - 0.85373472095314 * r;
}

float snoise(vec3 v)
{
    const vec2  C = vec2(1.0/6.0, 1.0/3.0);
    const vec4  D = vec4(0.0, 0.5, 1.0, 2.0);

    vec3 i  = floor(v + dot(v, C.yyy));
    vec3 x0 = v - i + dot(i, C.xxx);

    vec3 g = step(x0.yzx, x0.xyz);
    vec3 l = 1.0 - g;
    vec3 i1 = min(g.xyz, l.zxy);
    vec3 i2 = max(g.xyz, l.zxy);

    vec3 x1 = x0 - i1 + C.xxx;
    vec3 x2 = x0 - i2 + C.yyy;
    vec3 x3 = x0 - D.yyy;

    i = mod(i, 289.0);
    vec4 p = permute(
              permute(
                permute(i.z + vec4(0.0, i1.z, i2.z, 1.0))
              + i.y + vec4(0.0, i1.y, i2.y, 1.0))
              + i.x + vec4(0.0, i1.x, i2.x, 1.0));

    vec4 j = p - 49.0 * floor(p / 49.0);
    vec4 x_ = floor(j / 7.0);
    vec4 y_ = floor(j - 7.0 * x_);

    vec4 x = (x_ * 2.0 + 0.5) / 7.0 - 1.0;
    vec4 y = (y_ * 2.0 + 0.5) / 7.0 - 1.0;

    vec4 h = 1.0 - abs(x) - abs(y);
    vec4 b0 = vec4(x.xy, y.xy);
    vec4 b1 = vec4(x.zw, y.zw);

    vec4 s0 = floor(b0) * 2.0 + 1.0;
    vec4 s1 = floor(b1) * 2.0 + 1.0;
    vec4 sh = -step(h, vec4(0.0));

    vec4 a0 = b0.xzyw + s0.xzyw * sh.xxyy;
    vec4 a1 = b1.xzyw + s1.xzyw * sh.zzww;

    vec3 p0 = vec3(a0.xy, h.x);
    vec3 p1 = vec3(a0.zw, h.y);
    vec3 p2 = vec3(a1.xy, h.z);
    vec3 p3 = vec3(a1.zw, h.w);

    vec4 norm = taylorInvSqrt(vec4(
        dot(p0,p0), dot(p1,p1),
        dot(p2,p2), dot(p3,p3)
    ));
    p0 *= norm.x;
    p1 *= norm.y;
    p2 *= norm.z;
    p3 *= norm.w;

    vec4 m = max(0.6 - vec4(
        dot(x0,x0), dot(x1,x1),
        dot(x2,x2), dot(x3,x3)
    ), 0.0);
    m = m * m;

    return 42.0 * dot(m * m, vec4(
        dot(p0,x0), dot(p1,x1),
        dot(p2,x2), dot(p3,x3)
    ));
}

// True curl noise
vec3 curlNoise(vec3 p)
{
    const float e = 0.1;

    float nx1 = snoise(p + vec3(e, 0, 0));
    float nx2 = snoise(p - vec3(e, 0, 0));
    float ny1 = snoise(p + vec3(0, e, 0));
    float ny2 = snoise(p - vec3(0, e, 0));
    float nz1 = snoise(p + vec3(0, 0, e));
    float nz2 = snoise(p - vec3(0, 0, e));

    float x = ny1 - ny2 - nz1 + nz2;
    float y = nz1 - nz2 - nx1 + nx2;
    float z = nx1 - nx2 - ny1 + ny2;

    return normalize(vec3(x, y, z));
}

vec3 multiOctaveCurlNoise(vec3 p, float time, float temperature)
{
    vec3 curl = vec3(0.0);

    float amp = 1.0;
    float freq = 1.0;

    for (int i = 0; i < 3; i++)
    {
        vec3 offset = vec3(0.0, time * (0.2 + 0.3 * float(i)), 0.0);
        curl += curlNoise(p * freq + offset) * amp;

        freq *= 2.0;
        amp  *= 0.5;
    }

    // Fire-specific shaping
    curl.y *= 0.3;                 // keep buoyancy dominant
    curl *= mix(0.5, 2.0, temperature);

    return normalize(curl);
}


//////////////////////////////

void respawn(inout Particle P, uint id)
{
    uint seed = hash(id * 9781u + uint(u_time * 10.0));//1000.0));

    // particle params update

#if 0
    // V1 - long narrow flame - torch like
    vec3 radius = vec3(
        rand(seed) - 0.5,
        rand(seed) * 0.2,
        rand(seed) - 0.5
    );
    P.pos_age.xyz = u_emitterPos + radius;
#else
    // V2 - more spreaded flame - firecmap like
    const float c_PI = 3.1415926;
    float angle = rand(seed) * 2.0 * c_PI;// angle in redians
    float radius = rand(seed) * 10.0;// * 0.1;

    // NOTE! The emitter generates a circle with its points in polar coordinates:
    // x = radius * cos(angle)
    // y = radius * sin(angle)
    P.pos_age.xyz = u_emitterPos + vec3(cos(angle), 0.0, sin(angle)) * radius;
#endif

    P.pos_age.w = 0.0; // age

    P.vel_life.xyz = vec3(0.0, 1.5 + rand(seed), 0.0); // velocity - only on y
    //P.vel_life.w = 2.0 + rand(seed) * 1.5; // life
    P.vel_life.w = 5.0 + rand(seed) * 10.0;

    //P.params.x = 0.15 + rand(seed) * 0.5; // size
    P.params.x = 0.5 + rand(seed) * 2.5;
    //P.params.x = 2.0 + rand(seed) * 1.5;
    P.params.y = 1.0;                    // temperature
    P.params.z = float(seed); // unused
}

void main()
{
    uint id = gl_GlobalInvocationID.x; // id of the crr local thread of the global invocation group
    if (id >= particles.length()) return;

    Particle P = particles[id];

    if (P.pos_age.w >= P.vel_life.w)
    {
	respawn(P, id);
        particles[id] = P;
        return;
    }

    // sim update

    float temp = clamp(1.0 - P.pos_age.w / P.vel_life.w, 0.0, 1.0) * 0.9;//0.75; // temperature
    vec3 buoyancy = vec3(0.0, 1.0, 0.0) * 1.5;
    //vec3 turbulence = simpleNoise(P.pos_age.xyz * 2.0 + u_time * 0.2) * 1.5;
    //vec3 turbulence = multiOctaveSimpleNoise(P.pos_age.xyz * 2.0, u_time * 0.2, temp) * 1.5;
    vec3 turbulence = curlNoise(P.pos_age.xyz * 2.0 + u_time * 0.2) * 2.0;
    //vec3 turbulence = multiOctaveCurlNoise(P.pos_age.xyz * 2.0, u_time * 0.2, temp) * 1.5;
    vec3 drag = - P.vel_life.xyz * 0.3;// * 0.6;

    P.vel_life.xyz += (buoyancy + turbulence + drag) * u_dt; // velocity
    P.pos_age.xyz  += P.vel_life.xyz * u_dt; // pos
    P.pos_age.w    += u_dt; // age

    // Cool down over time & decay
    P.params.y = temp; // temperature

    particles[id] = P;
}
