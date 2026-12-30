#version 450
// VS_638c86945cce  profile=vs_1_1  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[4]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 7) in vec4 _in_v1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;


void main() {
    vec4 r0 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    r0.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    r0.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    r0.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    _oPos = r0.xyzw;
    _out_l3 = r0.xyzw;
    _out_l4.xy = _in_v1.xy;
    gl_Position = _oPos;
}
