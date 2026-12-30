#version 450
// VS_2f5090ea676f  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 1) in vec4 _in_v4;
layout(location = 2) in vec4 _in_v5;
layout(location = 3) in vec4 _in_v1;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;

const vec4 _def_c72 = vec4(4.0, 1.0, 0.0, 0.200000003);
const vec4 _def_c73 = vec4(0.833333313, 0.0, 0.0, 0.0);

ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    r0.xyz = fract(_in_v5.xyz);
    r0.xyz = ((-(r0.xyz)) + _in_v5.xyz);
    r0.xyz = (r0.xyz * _def_c72.xxx);
    a0.xyz = ivec3(floor(r0.xyz + 0.5));
    r0 = (_in_v4.yyyy * vs_c[clamp(0 + a0.y, 0, 255)].xyzw);
    r0 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r0.xyzw);
    r0 = (vs_c[clamp(0 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r0.xyzw);
    r1 = (_in_v0.xyzx * _def_c72.yyyz + _def_c72.zzzy);
    r2.x = dot(r1.xyzw, r0.xyzw);
    r0.x = dot(_in_v1.xyz, r0.xyz);
    r3 = (_in_v4.yyyy * vs_c[clamp(1 + a0.y, 0, 255)].xyzw);
    r3 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r3.xyzw);
    r3 = (vs_c[clamp(1 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r3.xyzw);
    r2.y = dot(r1.xyzw, r3.xyzw);
    r0.y = dot(_in_v1.xyz, r3.xyz);
    r3 = (_in_v4.yyyy * vs_c[clamp(2 + a0.y, 0, 255)].xyzw);
    r3 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r3.xyzw);
    r3 = (vs_c[clamp(2 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r3.xyzw);
    r2.z = dot(r1.xyzw, r3.xyzw);
    r0.z = dot(_in_v1.xyz, r3.xyz);
    r3 = (_in_v4.yyyy * vs_c[clamp(3 + a0.y, 0, 255)].xyzw);
    r3 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v4.xxxx + r3.xyzw);
    r3 = (vs_c[clamp(3 + a0.z, 0, 255)].xyzw * _in_v4.zzzz + r3.xyzw);
    r2.w = dot(r1.xyzw, r3.xyzw);
    r0.w = dot(_in_v1.xyz, r3.xyz);
    _oPos.x = dot(r2.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r2.xyzw, vs_c[65].xyzw);
    _oPos.z = dot(r2.xyzw, vs_c[66].xyzw);
    _oPos.w = dot(r2.xyzw, vs_c[67].xyzw);
    r0.x = dot(r0.xyzw, vs_c[68].xyzw);
    r0.x = max(r0.x, _def_c72.z);
    r0.x = min(r0.x, _def_c72.y);
    r0.x = (r0.x + _def_c72.w);
    r0.x = (r0.x * _def_c73.x);
    r1.xyz = vs_c[69].xyz;
    r0.xyz = (r1.xyz * r0.xxx + vs_c[70].xyz);
    r0.xyz = (r0.xyz + vs_c[71].xyz);
    _out_l5.xyz = (r0.xyz * _in_v2.xyz);
    _out_l4.xy = _in_v3.xy;
    gl_Position = _oPos;
}
