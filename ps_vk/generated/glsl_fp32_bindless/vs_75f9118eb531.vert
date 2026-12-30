#version 450
// VS_75f9118eb531  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c68 = vec4(15.1000004, 4.0, 1.0, 0.0);
const vec4 _def_c69 = vec4(10.0, 0.0, 1.0, 0.0);

ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    r0.x = (_in_v1.z * _def_c68.x);
    r0.y = fract(r0.x);
    r0.z = (r0.x + (-(r0.y)));
    r0.y = (((-(r0.y)) < r0.y) ? float(1.0) : float(0.0));
    r0.x = ((r0.x < (-(r0.x))) ? float(1.0) : float(0.0));
    r0.x = (r0.x * r0.y + r0.z);
    r0.x = (r0.x * _def_c68.y);
    a0.x = int(floor(r0.x + 0.5));
    r0.zw = _def_c68.zw;
    r0.xyz = (vs_c[clamp(3 + a0.x, 0, 255)].xyx * r0.zzw + r0.wwz);
    r1.xyz = (_in_v0.xyx * _def_c69.xxy + _def_c69.yyz);
    r0.w = dot(r1.xyz, r0.xyz);
    r1 = (_in_v0.xyzx * _def_c69.xxxy + _def_c69.yyyz);
    r0.x = dot(r1.xyzw, vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    r0.y = dot(r1.xyzw, vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    r0.z = dot(r1.xyzw, vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    _oPos.x = dot(r0.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[65].xyzw);
    r1.x = dot(r0.xyzw, vs_c[66].xyzw);
    r1.y = dot(r0.xyzw, vs_c[67].xyzw);
    _oPos.zw = r1.xy;
    _out_l3.xy = r1.xy;
    gl_Position = _oPos;
}
