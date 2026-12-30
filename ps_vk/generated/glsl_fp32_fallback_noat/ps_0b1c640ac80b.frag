#version 450
// PS_0b1c640ac80b  profile=ps_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;
layout(location = 1) out vec4 _out_c1;

const vec4 _def_c0 = vec4(0.0, 0.0, 0.0, 0.0);
const vec4 _def_c1 = vec4(0.5, 0.5, 0.5, 1.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    vec4 oC1 = vec4(0.0);
    float _oDepth = 0.0;
    r0 = texture(u_s0, _in_l3.xy);
    _oDepth = (r0.x).x;
    r0 = _def_c0.xxxx;
    oC0 = r0.xyzw;
    r0 = _def_c1.xyzw;
    oC1 = r0.xyzw;
    _out_c0 = oC0;
    _out_c1 = oC1;
    gl_FragDepth = clamp(_oDepth, 0.0, 1.0);
}
