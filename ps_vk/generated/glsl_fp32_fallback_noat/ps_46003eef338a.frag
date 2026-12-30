#version 450
// PS_46003eef338a  profile=ps_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[2]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c2 = vec4(0.5, 0.0, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xy = ps_c[0].xy;
    r0.xy = (_in_l3.xy * r0.xy + _def_c2.xx);
    r0.zw = fract(r0.yx);
    r0.xy = (r0.xy + (-(r0.wz)));
    r0.xy = (r0.xy * ps_c[1].xy);
    r0 = texture(u_s0, r0.xy);
    oC0 = r0.xyzw;
    _out_c0 = oC0;
}
