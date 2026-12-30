#version 450
// VS_f64a610da777  profile=vs_3_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[10]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v3;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c10 = vec4(1.0, 0.0, -0.0187292993, 0.0742610022);
const vec4 _def_c11 = vec4(-0.212114394, 1.57072878, -2.0, 3.14159274);
const vec4 _def_c12 = vec4(6.28318548, 0.159154937, 0.5, -3.14159274);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}
float ps_rsq(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? 0.0 : inversesqrt(ax);
#else
    return inversesqrt(ax);
#endif
}
float ps_pow(float b, float e) {
    float ab = abs(b);
#if PS_VK_SAFE_MATH
    if (ab == 0.0) return (e == 0.0) ? 1.0 : 0.0;
#endif
    return pow(ab, e);
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    r0.xy = _def_c10.xy;
    r0.yzw = (r0.xxy * vs_c[4].xyx);
    r1.xyz = (_def_c10.xxy * _in_v3.xyx);
    r0.y = dot(r0.yzw, r1.xyz);
    r0.z = (abs(r0.y) * _def_c10.z + _def_c10.w);
    r0.z = (r0.z * abs(r0.y) + _def_c11.x);
    r0.z = (r0.z * abs(r0.y) + _def_c11.y);
    r0.w = ((-abs(r0.y)) + _def_c10.x);
    r0.y = ((r0.y < (-(r0.y))) ? float(1.0) : float(0.0));
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r0.z = (r0.z * r0.w);
    r0.w = (r0.z * _def_c11.z + _def_c11.w);
    r0.y = (r0.w * r0.y + r0.z);
    r0.z = ((-(r0.y)) + _def_c12.x);
    r1.x = mix(r0.z, r0.y, vs_c[6].x);
    r0.y = (r1.x * _def_c12.y + _def_c12.z);
    r0.y = fract(r0.y);
    r0.y = (r0.y * _def_c12.x + _def_c12.w);
    r1.xy = vec2(cos(r0.y), sin(r0.y));
    r0.yzw = (r1.yyx * _in_v0.yxy);
    r1.x = (r1.x * _in_v0.x + (-(r0.y)));
    r1.y = (r0.w + r0.z);
    r1.zw = _in_v0.zw;
    _oPos.x = dot(r1.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r1.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(r1.xyzw, vs_c[3].xyzw);
    r0.y = dot(r1.xyzw, vs_c[2].xyzw);
    r0.z = ((-(r0.y)) + vs_c[8].x);
    _oPos.z = r0.y;
    r0.y = clamp((r0.z * vs_c[8].y), float(0.0), float(1.0));
    r0.y = ((-(r0.y)) + _def_c10.x);
    r1.x = ps_pow(r0.y, vs_c[8].w);
    r0.y = (r1.x * vs_c[8].z);
    _out_l4.x = (r0.y * (-(vs_c[9].x)) + r0.x);
    _out_l3.xy = _in_v2.xy;
    _out_l3.z = vs_c[7].x;
    _out_l3.w = _in_v1.y;
    gl_Position = _oPos;
}
