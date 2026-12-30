#version 450
// PS_e2346fddfdd5  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[8]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 9) in vec4 _in_l9;
layout(location = 10) in vec4 _in_l10;
layout(location = 0) out vec4 _out_c0;


void main() {
    f16vec4 r0 = f16vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    f16vec4 r2 = f16vec4(0.0);
    f16vec4 r3 = f16vec4(0.0);
    f16vec4 r4 = f16vec4(0.0);
    f16vec4 r5 = f16vec4(0.0);
    f16vec4 r6 = f16vec4(0.0);
    f16vec4 r7 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l4.xy));
    r1 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy));
    r2 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l5.xy));
    r3 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l6.xy));
    r4 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l7.xy));
    r5 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l8.xy));
    r6 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l9.xy));
    r7 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l10.xy));
    r0 = (r0.xyzw * f16vec4(ps_c[1].xxxx));
    r0 = (r1.xyzw * f16vec4(ps_c[0].xxxx) + r0.xyzw);
    r0 = (r2.xyzw * f16vec4(ps_c[2].xxxx) + r0.xyzw);
    r0 = (r3.xyzw * f16vec4(ps_c[3].xxxx) + r0.xyzw);
    r0 = (r4.xyzw * f16vec4(ps_c[4].xxxx) + r0.xyzw);
    r0 = (r5.xyzw * f16vec4(ps_c[5].xxxx) + r0.xyzw);
    r0 = (r6.xyzw * f16vec4(ps_c[6].xxxx) + r0.xyzw);
    r0 = (r7.xyzw * f16vec4(ps_c[7].xxxx) + r0.xyzw);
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
