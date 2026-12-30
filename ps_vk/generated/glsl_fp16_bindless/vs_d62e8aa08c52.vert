#version 450
// VS_d62e8aa08c52  profile=vs_2_0  mode=fp32  bindless=1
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

const vec4 _def_c7 = vec4(1.0, 0.0, 1.29999995, 0.25);
const vec4 _def_c8 = vec4(0.5, -0.25, 3.0, 3.20367098);
const vec4 _def_c9 = vec4(2.83257604, 2.0, -1.0, 0.200000003);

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
vec4 ps_lit(vec4 s) {
    float pw = clamp(s.w, -127.9961, 127.9961);
    float z = (s.x >= 0.0 && s.y >= 0.0) ? ps_pow(max(s.y, 0.0), pw) : 0.0;
    return vec4(1.0, max(s.x, 0.0), z, 1.0);
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l2 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    r0 = (_in_v2.xxxx * _def_c7.xxyy + _def_c7.yyzz);
    r0 = ps_lit(r0.xyzw);
    r0.x = r0.z;
    r1 = (_in_v2.yyxx * _def_c7.xxyy + _def_c7.yyzz);
    r1 = ps_lit(r1.xyzw);
    r0.y = r1.z;
    r1 = (_in_v2.zzxx * _def_c7.xxyy + _def_c7.yyzz);
    r1 = ps_lit(r1.xyzw);
    r0.z = r1.z;
    _out_l0.xyz = (r0.xyz + r0.xyz);
    r0.xy = (_in_v0.xy * _def_c7.ww);
    r0.xy = vec2(greaterThanEqual(r0.xy, (-(r0.xy))));
    r0.xy = (r0.xy * _def_c8.xx + _def_c8.yy);
    r0.z = ps_rcp(r0.x);
    r0.z = (r0.z * _in_v0.x);
    r0.z = fract(r0.z);
    r0.x = (r0.x * r0.z + _def_c8.z);
    r0.x = (r0.x * _def_c8.w);
    r0.x = exp2(r0.x);
    r0.z = ps_rcp(r0.y);
    r0.z = (r0.z * _in_v0.y);
    r0.z = fract(r0.z);
    r0.y = (r0.y * r0.z + _def_c8.z);
    r0.y = (r0.y * _def_c9.x);
    r0.y = exp2(r0.y);
    r0.x = (r0.x * r0.y);
    r0.y = ((r0.x >= (-(r0.x))) ? float(1.0) : float(0.0));
    r0.y = (r0.y * _def_c9.y + _def_c9.z);
    r0.z = ps_rcp(r0.y);
    r0.x = (r0.x * r0.z);
    r0.x = fract(r0.x);
    r0.x = (r0.y * r0.x);
    r0.x = (r0.x * r0.x);
    _out_l0.w = (r0.x * _def_c8.z);
    r0.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    r1.x = dot(_in_v0.xyzw, vs_c[1].xyzw);
    r1.y = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.yz = (-(r1.xy));
    r1.z = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.yw = (r0.xy + r1.zz);
    _oPos.x = r0.x;
    r0.x = (r0.z + vs_c[4].x);
    _out_l4.xy = (r0.yw * _def_c8.xx);
    r0.x = (r0.x * vs_c[4].y);
    r0.x = max(r0.x, _def_c7.y);
    r0.x = min(r0.x, _def_c7.x);
    r0.x = ((-(r0.x)) + _def_c7.x);
    r1.w = ps_pow(r0.x, vs_c[4].w);
    r0.x = (r1.w * vs_c[4].z);
    r2.x = _def_c7.x;
    _out_l2 = (r0.xxxx * (-(vs_c[5].xxxx)) + r2.xxxx);
    _oPos.yzw = r1.xyz;
    _out_l4.zw = r1.yz;
    _out_l3.xy = _in_v3.xy;
    _out_l3.zw = (_in_v0.xy * _def_c9.ww);
    _out_l5 = _in_v4.xyzw;
    _out_l6 = _in_v0.xyzw;
    _out_l7.xyz = _in_v1.xyz;
    _out_l8.xyz = vs_c[6].xyz;
    gl_Position = _oPos;
}
