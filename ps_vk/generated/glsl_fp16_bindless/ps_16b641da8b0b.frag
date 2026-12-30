#version 450
// PS_16b641da8b0b  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[4]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c4 = vec4(1.0, 0.0, 0.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}

void main() {
    f16vec4 r0 = f16vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    f16vec4 r2 = f16vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy));
    r1.w = ((-(float16_t(_in_l4.x))) + float16_t(_def_c4.x));
    r1.xyz = (r1.www * f16vec3(ps_c[1].xyz));
    r2.xyz = f16vec3(ps_c[2].xyz);
    r2.xyz = (r2.xyz * f16vec3(_in_l3.www) + f16vec3(ps_c[3].xyz));
    r2.xyz = (r0.xyz * r2.xyz);
    r1.xyz = (r2.xyz * f16vec3(_in_l4.xxx) + r1.xyz);
    r2.xyz = (r1.xyz + f16vec3(ps_c[0].xxx));
    r3.x = ps_rcp(float(r2.x));
    r3.y = ps_rcp(float(r2.y));
    r3.z = ps_rcp(float(r2.z));
    r0.xyz = (r1.xyz * f16vec3(r3.xyz));
    oC0 = vec4(r0.xyzw);
    uint _at = pc.alpha_cfg.x;
    if ((_at & 1u) != 0u) {
        uint _af = (_at >> 1u) & 15u;
        float _ar = float((_at >> 8u) & 255u) / 255.0;
        float _av = oC0.a;
        bool _ok = (_af == 8u) || (_af == 2u && _av < _ar) || (_af == 3u && _av == _ar) || (_af == 4u && _av <= _ar) || (_af == 5u && _av > _ar) || (_af == 6u && _av != _ar) || (_af == 7u && _av >= _ar);
        if (!_ok) discard;
    }
    _out_c0 = oC0;
}
