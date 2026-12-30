#version 450
// PS_0a371dd373b2  profile=ps_2_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 2) uniform texture3D g_tex3d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c1 = vec4(1.0, 0.0, 0.0, 0.0);


void main() {
    vec4 r0 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xy = _in_l3.xy;
    r0.z = ps_c[0].x;
    r0 = texture(sampler3D(g_tex3d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xyz);
    r0.w = _def_c1.x;
    oC0 = r0.xyzw;
    _out_c0 = oC0;
}
