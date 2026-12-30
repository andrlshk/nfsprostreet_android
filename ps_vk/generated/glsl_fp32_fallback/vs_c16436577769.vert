#version 450
// VS_c16436577769  profile=vs_3_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[7]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 8) in vec4 _in_v3;
layout(location = 9) in vec4 _in_v4;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c7 = vec4(0.00392156886, 0.0, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.x = dot(vs_c[4].xyzw, _in_v3.xyzw);
    r0.x = (r0.x + vs_c[6].x);
    r0.y = dot(vs_c[5].xyzw, _in_v4.xyzw);
    r0.x = (r0.x + r0.y);
    _out_l0.x = (r0.x * _def_c7.x);
    _out_l0.y = _in_v1.w;
    _out_l3.xy = _in_v2.xy;
    gl_Position = _oPos;
}
