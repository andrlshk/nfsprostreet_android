#version 450
// VS_8413e2243c22  profile=vs_1_1  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 1) in vec4 _in_v1;
layout(location = 2) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c68 = vec4(4.0, 1.0, 0.0, 0.0);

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
    r4.y = fract(_in_v2.z);
    r0.z = r4.y;
    r0.xy = fract(_in_v2.xy);
    r0.xyz = ((-(r0.xyz)) + _in_v2.xyz);
    r0.xyz = (r0.xyz * _def_c68.xxx);
    a0.x = int(floor(r0.y + 0.5));
    r1 = (_in_v1.yyyy * vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r0.x + 0.5));
    r1 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v1.xxxx + r1.xyzw);
    a0.x = int(floor(r0.z + 0.5));
    r1 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v1.zzzz + r1.xyzw);
    r2 = (_in_v0.xyzx * _def_c68.yyyz + _def_c68.zzzy);
    r1.x = dot(r2.xyzw, r1.xyzw);
    a0.x = int(floor(r0.y + 0.5));
    r3 = (_in_v1.yyyy * vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r0.x + 0.5));
    r3 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v1.xxxx + r3.xyzw);
    a0.x = int(floor(r0.z + 0.5));
    r3 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v1.zzzz + r3.xyzw);
    r1.y = dot(r2.xyzw, r3.xyzw);
    a0.x = int(floor(r0.y + 0.5));
    r3 = (_in_v1.yyyy * vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r0.x + 0.5));
    r3 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v1.xxxx + r3.xyzw);
    a0.x = int(floor(r0.z + 0.5));
    r3 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v1.zzzz + r3.xyzw);
    r1.z = dot(r2.xyzw, r3.xyzw);
    a0.x = int(floor(r0.y + 0.5));
    r3 = (_in_v1.yyyy * vs_c[clamp(3 + a0.x, 0, 255)].xyzw);
    a0.x = int(floor(r0.x + 0.5));
    r3 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v1.xxxx + r3.xyzw);
    a0.x = int(floor(r0.z + 0.5));
    r0 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v1.zzzz + r3.xyzw);
    r1.w = dot(r2.xyzw, r0.xyzw);
    r0.x = dot(r1.xyzw, vs_c[64].xyzw);
    r0.y = dot(r1.xyzw, vs_c[65].xyzw);
    r0.z = dot(r1.xyzw, vs_c[66].xyzw);
    r0.w = dot(r1.xyzw, vs_c[67].xyzw);
    _oPos = r0.xyzw;
    _out_l3 = r0.xyzw;
    _out_l4.xy = _def_c68.zz;
    gl_Position = _oPos;
}
