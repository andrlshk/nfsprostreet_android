#version 450
// VS_88c302a9701d  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c64 = vec4(60.0, 0.5, 0.159154937, 0.0);
const vec4 _def_c65 = vec4(6.28318548, -3.14159274, 1.0, -1.0);
const vec4 _def_c66 = vec4(0.0, 1.0, 0.0, 0.0);
const vec4 _def_c67 = vec4(-1.55009923e-06, -2.17013894e-05, 0.00260416674, 0.00026041668);
const vec4 _def_c68 = vec4(-0.020833334, -0.125, 1.0, 0.5);

ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    r0.x = (_in_v1.w * _def_c64.x + _def_c64.y);
    r0.y = fract(r0.x);
    r0.z = (r0.x + (-(r0.y)));
    r0.y = (((-(r0.y)) < r0.y) ? float(1.0) : float(0.0));
    r0.x = ((r0.x < (-(r0.x))) ? float(1.0) : float(0.0));
    r0.x = (r0.x * r0.y + r0.z);
    a0.x = int(floor(r0.x + 0.5));
    r0.zw = vs_c[clamp(0 + a0.x, 0, 255)].zw;
    r0.x = (r0.w * _def_c64.z + _def_c64.y);
    r0.x = fract(r0.x);
    r0.x = (r0.x * _def_c65.x + _def_c65.y);
    r1.xy = vec2(cos(r0.x), sin(r0.x));
    r0.xy = (r1.xy * _def_c65.zw);
    r1.xy = r1.yx;
    r0.w = vs_c[clamp(0 + a0.x, 0, 255)].x;
    r2.x = dot(_in_v0.xyw, r0.xyw);
    r1.z = vs_c[clamp(0 + a0.x, 0, 255)].y;
    r0 = (r0.zzzz * _def_c66.xxxy + _def_c66.xxyx);
    r2.y = dot(_in_v0.xyw, r1.xyz);
    r2.z = dot(_in_v0.xyzw, r0.xyzw);
    r2.w = _in_v0.w;
    _oPos.x = dot(r2.xyzw, vs_c[60].xyzw);
    _oPos.y = dot(r2.xyzw, vs_c[61].xyzw);
    _oPos.z = dot(r2.xyzw, vs_c[62].xyzw);
    _oPos.w = dot(r2.xyzw, vs_c[63].xyzw);
    _out_l3.xy = _in_v2.xy;
    _out_l0 = _in_v1.xyzw;
    gl_Position = _oPos;
}
