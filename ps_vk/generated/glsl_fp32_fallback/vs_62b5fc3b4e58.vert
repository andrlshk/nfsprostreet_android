#version 450
// VS_62b5fc3b4e58  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[7]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c7 = vec4(0.0, 1.0, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.x = dot(_in_v1.xyz, vs_c[6].xyz);
    r0.x = max(r0.x, _def_c7.x);
    r0.x = min(r0.x, _def_c7.y);
    _out_l4.xyz = (r0.xxx * vs_c[5].xyz);
    _out_l3.xyz = (_in_v2.xyx * _def_c7.yyx + _def_c7.xxy);
    _out_l3.w = vs_c[4].x;
    gl_Position = _oPos;
}
