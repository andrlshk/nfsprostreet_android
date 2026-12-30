#version 450
// PS_541b211bc55b  profile=ps_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;
layout(set = 0, binding = 3) uniform sampler2D u_s1;

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c0 = vec4(1.0, 0.5, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = texture(u_s0, _in_l3.xy);
    r1 = texture(u_s1, _in_l3.xy);
    r0.w = ((-(r1.w)) + _def_c0.x);
    r0.xyz = (r0.xyz * r0.www + r1.xyz);
    r0.w = (r1.w * _def_c0.y);
    oC0 = r0.xyzw;
    _out_c0 = oC0;
}
