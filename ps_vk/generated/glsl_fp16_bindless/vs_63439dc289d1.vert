#version 450
// VS_63439dc289d1  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[8]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 7) in vec4 _in_v1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c8 = vec4(1.0, 0.0, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    r0 = (_in_v0.xyzx * _def_c8.xxxy + _def_c8.yyyx);
    _oPos.x = dot(r0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[3].xyzw);
    _out_l4.x = dot(r0.xyzw, vs_c[4].xyzw);
    _out_l4.y = dot(r0.xyzw, vs_c[5].xyzw);
    _out_l4.z = dot(r0.xyzw, vs_c[6].xyzw);
    _out_l4.w = dot(r0.xyzw, vs_c[7].xyzw);
    _out_l3 = (_in_v1.xyxx * _def_c8.xxyy + _def_c8.yyxx);
    gl_Position = _oPos;
}
