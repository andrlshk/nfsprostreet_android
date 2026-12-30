#version 450
// VS_42d0549dd17e  profile=vs_1_1  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 1) in vec4 _in_v2;
layout(location = 2) in vec4 _in_v3;
layout(location = 7) in vec4 _in_v1;
layout(location = 8) in vec4 _in_v4;
layout(location = 9) in vec4 _in_v5;
layout(location = 10) in vec4 _in_v6;
layout(location = 11) in vec4 _in_v7;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;

const vec4 _def_c94 = vec4(0.0, 4.0, 1.0, 10.0);

float ps_rsq(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? 0.0 : inversesqrt(ax);
#else
    return inversesqrt(ax);
#endif
}
ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 r6 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    r0.x = dot(vs_c[68].xyzw, _in_v4.xyzw);
    r0.y = dot(vs_c[69].xyzw, _in_v5.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[70].xyzw, _in_v6.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[71].xyzw, _in_v7.xyzw);
    r0.x = (r0.x + r0.y);
    r1.x = dot(vs_c[72].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[73].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[74].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[75].xyzw, _in_v7.xyzw);
    r0.y = (r1.x + r1.y);
    r1.x = dot(vs_c[76].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[77].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[78].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[79].xyzw, _in_v7.xyzw);
    r0.z = (r1.x + r1.y);
    r6.y = fract(_in_v3.z);
    r1.z = r6.y;
    r1.xy = fract(_in_v3.xy);
    r1.xyz = ((-(r1.xyz)) + _in_v3.xyz);
    r1.xyz = (r1.xyz * _def_c94.yyy);
    a0.x = int(floor(r1.y + 0.5));
    r2 = (_in_v2.yyyy * vs_c[clamp(3 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r1.x + 0.5));
    r2 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r2.xyzw);
    a0.x = int(floor(r1.z + 0.5));
    r2 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v2.zzzz + r2.xyzw);
    r0.w = _def_c94.z;
    r2.w = dot(r0.xyzw, r2.xyzw);
    a0.x = int(floor(r1.y + 0.5));
    r3 = (_in_v2.yyyy * vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r1.x + 0.5));
    r3 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r3.xyzw);
    a0.x = int(floor(r1.z + 0.5));
    r3 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v2.zzzz + r3.xyzw);
    r2.x = dot(r0.xyzw, r3.xyzw);
    a0.x = int(floor(r1.y + 0.5));
    r4 = (_in_v2.yyyy * vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r1.x + 0.5));
    r4 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r4.xyzw);
    a0.x = int(floor(r1.z + 0.5));
    r4 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v2.zzzz + r4.xyzw);
    r2.y = dot(r0.xyzw, r4.xyzw);
    a0.x = int(floor(r1.y + 0.5));
    r5 = (_in_v2.yyyy * vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r1.x + 0.5));
    r5 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r5.xyzw);
    a0.x = int(floor(r1.z + 0.5));
    r1 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v2.zzzz + r5.xyzw);
    r2.z = dot(r0.xyzw, r1.xyzw);
    _oPos.x = dot(r2.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r2.xyzw, vs_c[65].xyzw);
    _oPos.z = dot(r2.xyzw, vs_c[66].xyzw);
    _oPos.w = dot(r2.xyzw, vs_c[67].xyzw);
    r0.x = dot(vs_c[80].xyzw, _in_v4.xyzw);
    r0.y = dot(vs_c[81].xyzw, _in_v5.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[82].xyzw, _in_v6.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[83].xyzw, _in_v7.xyzw);
    r0.x = (r0.x + r0.y);
    r2.x = dot(vs_c[84].xyzw, _in_v4.xyzw);
    r2.y = dot(vs_c[85].xyzw, _in_v5.xyzw);
    r2.x = (r2.x + r2.y);
    r2.y = dot(vs_c[86].xyzw, _in_v6.xyzw);
    r2.x = (r2.x + r2.y);
    r2.y = dot(vs_c[87].xyzw, _in_v7.xyzw);
    r0.y = (r2.x + r2.y);
    r2.x = dot(vs_c[88].xyzw, _in_v4.xyzw);
    r2.y = dot(vs_c[89].xyzw, _in_v5.xyzw);
    r2.x = (r2.x + r2.y);
    r2.y = dot(vs_c[90].xyzw, _in_v6.xyzw);
    r2.x = (r2.x + r2.y);
    r2.y = dot(vs_c[91].xyzw, _in_v7.xyzw);
    r0.z = (r2.x + r2.y);
    r2.x = dot(r0.xyz, r0.xyz);
    r2.x = ps_rsq(r2.x);
    r0.w = _def_c94.x;
    r0 = (r0.xyzw * r2.xxxx);
    r2.x = dot(r0.xyzw, r3.xyzw);
    r2.y = dot(r0.xyzw, r4.xyzw);
    r2.z = dot(r0.xyzw, r1.xyzw);
    r0.xyz = ((-(_in_v0.xyz)) + vs_c[92].xyz);
    r0.w = dot(r0.xyz, r0.xyz);
    r0.w = ps_rsq(r0.w);
    r0.xyz = (r0.xyz * r0.www);
    r0.w = dot(r0.xyz, r2.xyz);
    r1.x = (r0.w + r0.w);
    r0.w = max(r0.w, _def_c94.x);
    r0.xyz = (r2.xyz * (-(r1.xxx)) + r0.xyz);
    _out_l6.xyz = r2.xyz;
    _out_l4.xyz = (-(r0.xyz));
    r0.x = min(r0.w, _def_c94.z);
    r0.x = min(r0.x, vs_c[93].x);
    r0.x = (r0.x * vs_c[93].z);
    _out_l5 = (r0.xxxx * _def_c94.wwww);
    _out_l3.xy = _in_v1.xy;
    _out_l4.w = _def_c94.x;
    gl_Position = _oPos;
}
