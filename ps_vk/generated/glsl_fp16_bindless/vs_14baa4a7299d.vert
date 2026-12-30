#version 450
// VS_14baa4a7299d  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[4]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 7) in vec4 _in_v1;
layout(location = 8) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;


void main() {
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    _out_l3.xy = _in_v1.xy;
    _out_l3.zw = _in_v2.xy;
    gl_Position = _oPos;
}
