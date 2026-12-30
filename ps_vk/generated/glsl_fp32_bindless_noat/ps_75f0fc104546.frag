#version 450
// PS_75f0fc104546  profile=ps_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;

layout(location = 4) in vec4 _in_l4;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c0 = vec4(1.0, 0.0, 0.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    float _oDepth = 0.0;
    r0.w = ps_rcp(_in_l4.w);
    r0.x = (r0.w * _in_l4.z);
    _oDepth = (r0.x).x;
    r0 = _def_c0.xxxx;
    oC0 = r0.xyzw;
    _out_c0 = oC0;
    gl_FragDepth = clamp(_oDepth, 0.0, 1.0);
}
