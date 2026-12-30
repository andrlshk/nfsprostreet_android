#version 450
// PS_a632fa2a3b2b  profile=ps_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;

layout(location = 0) out vec4 _out_c0;

const vec4 _def_c0 = vec4(1.0, 1.0, 1.0, 0.5);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = _def_c0.xyzw;
    oC0 = r0.xyzw;
    _out_c0 = oC0;
}
