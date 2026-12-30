#version 450
// VS_20093e686c52  profile=vs_3_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[7]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 4) in vec4 _in_v4;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 2) out vec4 _out_l2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;

const vec4 _def_c7 = vec4(1.29999995, 0.25, 0.5, -0.25);
const vec4 _def_c8 = vec4(3.0, 3.20367098, 2.83257604, 1.0);
const vec4 _def_c9 = vec4(2.0, -1.0, 0.200000003, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}
float ps_pow(float b, float e) {
    float ab = abs(b);
#if PS_VK_SAFE_MATH
    if (ab == 0.0) return (e == 0.0) ? 1.0 : 0.0;
#endif
    return pow(ab, e);
}
float ps_log(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? -3.4028234e38 : log2(ax);
#else
    return log2(ax);
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l2 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    r0.x = ps_log(_in_v2.x);
    r0.y = ps_log(_in_v2.y);
    r0.z = ps_log(_in_v2.z);
    r0.xyz = (r0.xyz * _def_c7.xxx);
    r1.x = exp2(r0.x);
    r1.y = exp2(r0.y);
    r1.z = exp2(r0.z);
    _out_l0.xyz = (r1.xyz + r1.xyz);
    r0.xy = (_def_c7.yy * _in_v0.xy);
    r0.xy = vec2(greaterThanEqual(r0.xy, (-(r0.xy))));
    r0.xy = (r0.xy * _def_c7.zz + _def_c7.ww);
    r0.z = ps_rcp(r0.x);
    r0.z = (r0.z * _in_v0.x);
    r0.z = fract(r0.z);
    r0.x = (r0.x * r0.z + _def_c8.x);
    r0.x = (r0.x * _def_c8.y);
    r0.x = exp2(r0.x);
    r0.z = ps_rcp(r0.y);
    r0.z = (r0.z * _in_v0.y);
    r0.z = fract(r0.z);
    r0.y = (r0.y * r0.z + _def_c8.x);
    r0.y = (r0.y * _def_c8.z);
    r0.y = exp2(r0.y);
    r0.x = (r0.x * r0.y);
    r0.y = ((r0.x >= (-(r0.x))) ? float(1.0) : float(0.0));
    r0.y = (r0.y * _def_c9.x + _def_c9.y);
    r0.z = ps_rcp(r0.y);
    r0.x = (r0.x * r0.z);
    r0.x = fract(r0.x);
    r0.x = (r0.y * r0.x);
    r0.x = (r0.x * r0.x);
    _out_l0.w = (r0.x * _def_c8.x);
    r0.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    r1.x = dot(_in_v0.xyzw, vs_c[1].xyzw);
    r1.y = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.yz = (-(r1.xy));
    r1.z = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.yw = (r0.xy + r1.zz);
    _oPos.x = r0.x;
    r0.x = (r0.z + vs_c[4].x);
    _out_l4.xy = (r0.yw * _def_c7.zz);
    r0.x = clamp((r0.x * vs_c[4].y), float(0.0), float(1.0));
    r0.x = ((-(r0.x)) + _def_c8.w);
    r1.w = ps_pow(r0.x, vs_c[4].w);
    r0.x = (r1.w * vs_c[4].z);
    r0.w = _def_c8.w;
    _out_l2.x = (r0.x * (-(vs_c[5].x)) + r0.w);
    _oPos.yzw = r1.xyz;
    _out_l4.zw = r1.yz;
    _out_l3.xy = _in_v3.xy;
    _out_l3.zw = (_def_c9.zz * _in_v0.xy);
    _out_l5 = _in_v4.xyzw;
    _out_l6 = _in_v0.xyzw;
    _out_l7.xyz = _in_v1.xyz;
    _out_l8.xyz = vs_c[6].xyz;
    gl_Position = _oPos;
}
