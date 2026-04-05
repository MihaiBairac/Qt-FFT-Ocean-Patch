/* Author: BAIRAC MIHAI */

#version 450

uniform float u_time;
uniform vec3 u_cameraPos;
uniform vec2 u_cylinderSize; // x = radius, y = height

in vec3 vPos;
out vec4 fragColor;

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

float hash_vec3(vec3 p)
{
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

float noise(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);

    return mix(
        mix(mix(hash_vec3(i + vec3(0,0,0)), hash_vec3(i + vec3(1,0,0)), f.x),
            mix(hash_vec3(i + vec3(0,1,0)), hash_vec3(i + vec3(1,1,0)), f.x), f.y),
        mix(mix(hash_vec3(i + vec3(0,0,1)), hash_vec3(i + vec3(1,0,1)), f.x),
            mix(hash_vec3(i + vec3(0,1,1)), hash_vec3(i + vec3(1,1,1)), f.x), f.y),
        f.z
    );
}

// Simple curl-ish noise (cheap)
float simpleNoise(vec3 pos)
{
    // return length(vec3(
    //     sin(pos.y + u_time),
    //     sin(pos.z + u_time * 1.3),
    //     sin(pos.x + u_time * 0.7))
    // );

    return sin(pos.y) * sin(pos.z) * sin(pos.x);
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

float fbm (vec3 p)
{
    float v = 0.0; // final value
    float a = 0.5; // amplitude
    const int c_o = 5; // actaves

    for (int i = 0; i < c_o; i++)
    {
        v += a * noise(p);
        //v += a * simpleNoise(p);
        //v += a * snoise(p);
       // v += a * mix(noise(p), simpleNoise(p), 0.5);
       // v += a * noise(p) * snoise(p);
        //v += a * simpleNoise(p) * snoise(p);
       //  v += a * noise(curlNoise(p * 0.3));
        p *= 2.0;
        a *= 0.5;
    }
    return v;
    //return v * 0.5 + 0.5;
    //return v * 2.0 - 0.5;
}

float fireDensityCylinder(vec3 p)
{
    // Local cylinder space (centered at origin)
    p.y += u_cylinderSize.y * 0.5;// * 0.8; // * 0.5;

    // Vertical gradient (fade toward top)
    //float vertical = 1.0 - (p.y / u_cylinderSize.y);
    float vertical = 1.0 - smoothstep(0.0, u_cylinderSize.y, p.y);
    vertical = clamp(vertical, 0.0, 1.0);

    // Radial falloff
    float radial = 1.0 - smoothstep(0.0, u_cylinderSize.x, length(p.xz));

    // Animated noise distortion
    float speed = 10.0;
    float n = fbm(p * 4.0 + vec3(u_time, u_time * - 2.0 * speed, u_time)) * 1.5;

    float density = n * vertical * radial;

    //return clamp(density, 0.0, 1.0);
    return density;
}

// Blackbody-ish fire color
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

// Temperature field (drives color)
float fireTemperature(vec3 p, float d)
{
    //float temp = d * 2.0;
    float temp = d * (1.0 - p.y * 0.25);// * 1.5;
    //temp *= smoothstep(1.0, 0.0, p.y);

    return temp;
}

// intersect cylinder via a Signed Distance Function
float cylinderSDF(vec3 p)
{
    // Cylinder along OY axis
    vec2 d = abs(vec2(length(p.xz), p.y)) - vec2(u_cylinderSize.x, u_cylinderSize.y * 0.5);
    return min(max(d.x, d.y), 0.0) + length(max(d, 0.0));
}

void main()
{
    vec3 ro = u_cameraPos;
    vec3 rd = normalize(vPos - u_cameraPos);

    vec3 color = vec3(0.0);
    float alpha = 0.0;

    float t = 0.0;
    float transmit = 1.0;
    const int c_steps = 96;
    float stepSize = 1.0 / float(c_steps) * 4.0;
    for (int i = 0; i < c_steps; i++)
    {
        if (alpha > 0.99)
            break;

        vec3 pos = ro + rd * t;

        float dist = cylinderSDF(pos);
        if(dist > stepSize)
        {
            t += dist;
            continue;
        }

        float d = fireDensityCylinder(pos);
        if (d > 0.01)
        {
            // fire colour
            float temp = fireTemperature(pos, d);
            vec3 fireColour = fireColor(temp);
            // smoke colour
            float smoke = 1.0 + pos.y;
            //float smoke = 1.0 + temp * pos.y;
            //float smoke = pos.y;
            vec3 smokeColour = vec3(0.3);
            vec3 finalColor = mix(fireColour, smokeColour, smoke);

            vec3 emit = finalColor * d * 2.0;
            float absorb = exp(- d * 2.0 * stepSize);

            float a = d * 0.1;

            // Emissive front-to-back
            // fire colour + smoke
            //color += (1.0 - alpha) * finalColor * a;
            //color += (1.0 - alpha) * emit * a;
            color += transmit * emit * a;
            //color += transmit * emit * stepSize;
            transmit *= absorb;

            alpha += (1.0 - alpha) * a;
        }

        t += stepSize;
    }

    fragColor = vec4(color, alpha);
}
