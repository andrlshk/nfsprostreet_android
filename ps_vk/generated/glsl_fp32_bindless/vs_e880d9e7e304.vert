#version 450
// VS_e880d9e7e304  profile=vs_3_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 1) in vec4 _in_v4;
layout(location = 2) in vec4 _in_v5;
layout(location = 3) in vec4 _in_v1;
layout(location = 4) in vec4 _in_v6;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;

const vec4 _def_c71 = vec4(4.0, 1.0, 0.0, 0.0);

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
ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    r0.xyz = fract(_in_v5.xyz);
    r0.xyz = ((-(r0.xyz)) + _in_v5.xyz);
    r0.xyz = (r0.xyz * _def_c71.xxx);
    a0.xyz = ivec3(floor(r0.xyz + 0.5));
    r0 = (vs_c[clamp(3 + a0.y, 0, 255)].xyzw * _in_v4.yyyy);
    r0 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r0.xyzw);
    r0 = (vs_c[clamp(3 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r0.xyzw);
    _out_l4.w = dot(_in_v1.xyz, r0.xyz);
    r1 = (vs_c[clamp(0 + a0.y, 0, 255)].xyzw * _in_v4.yyyy);
    r1 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r1.xyzw);
    r1 = (vs_c[clamp(0 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r1.xyzw);
    _out_l5.x = dot(_in_v6.xyz, r1.xyz);
    r2 = (vs_c[clamp(1 + a0.y, 0, 255)].xyzw * _in_v4.yyyy);
    r2 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r2.xyzw);
    r2 = (vs_c[clamp(1 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r2.xyzw);
    _out_l5.y = dot(_in_v6.xyz, r2.xyz);
    r3 = (vs_c[clamp(2 + a0.y, 0, 255)].xyzw * _in_v4.yyyy);
    r3 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r3.xyzw);
    r3 = (vs_c[clamp(2 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r3.xyzw);
    _out_l5.z = dot(_in_v6.xyz, r3.xyz);
    _out_l5.w = dot(_in_v6.xyz, r0.xyz);
    r4 = (_in_v0.xyzx * _def_c71.yyyz + _def_c71.zzzy);
    r0.w = dot(r4.xyzw, r0.xyzw);
    r0.x = dot(r4.xyzw, r1.xyzw);
    r1.x = dot(_in_v1.xyz, r1.xyz);
    r0.y = dot(r4.xyzw, r2.xyzw);
    r1.y = dot(_in_v1.xyz, r2.xyz);
    r0.z = dot(r4.xyzw, r3.xyzw);
    r1.z = dot(_in_v1.xyz, r3.xyz);
    _oPos.x = dot(r0.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[65].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[67].xyzw);
    r1.w = dot(r0.xyzw, vs_c[66].xyzw);
    _out_l3 = r0.xyzw;
    r0.x = ((-(r1.w)) + vs_c[69].x);
    _oPos.z = r1.w;
    r0.x = clamp((r0.x * vs_c[69].y), float(0.0), float(1.0));
    r0.x = ((-(r0.x)) + _def_c71.y);
    r1.w = ps_pow(r0.x, vs_c[69].w);
    r0.x = (r1.w * vs_c[69].z);
    r0.y = _def_c71.y;
    _out_l6.z = (r0.x * (-(vs_c[70].x)) + r0.y);
    r0.xyz = (vs_c[68].xyz + (-(_in_v0.xyz)));
    vec3 _nrm_s_43 = r0.xyz;
    vec4 _nrm_v_43 = r0.xyzw * ps_rsq(dot(_nrm_s_43, _nrm_s_43));
    r2.xyz = _nrm_v_43.xyz;
    r0.x = dot((-(r2.xyz)), r1.xyz);
    r0.x = (r0.x + r0.x);
    _out_l7.xyz = (r1.xyz * (-(r0.xxx)) + (-(r2.xyz)));
    _out_l4.xyz = r1.xyz;
    _out_l6.xy = _in_v3.xy;
    _out_l7.w = _def_c71.z;
    _out_l8 = _in_v2.xyzw;
    gl_Position = _oPos;
}
