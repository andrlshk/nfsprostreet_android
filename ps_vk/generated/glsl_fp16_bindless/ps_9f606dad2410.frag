#version 450
// PS_9f606dad2410  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c1 = vec4(1.0, 0.0, -1.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = (_in_l4.xyxx * _def_c1.xxyy + _def_c1.yyyz);
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy, r0.w)));
    r1.xyz = (f16vec3(r0.xyz) * f16vec3(_in_l5.xyz));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l5.xyz) + f16vec3(ps_c[0].xxx)));
    oC0.w = float(float16_t(r0.w));
    r2.x = ps_rcp(r0.x);
    r2.y = ps_rcp(r0.y);
    r2.z = ps_rcp(r0.z);
    oC0.xyz = vec3((r1.xyz * f16vec3(r2.xyz)));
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
