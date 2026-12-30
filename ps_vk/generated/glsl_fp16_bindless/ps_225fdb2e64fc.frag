#version 450
// PS_225fdb2e64fc  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[15]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;


void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 r6 = vec4(0.0);
    vec4 r7 = vec4(0.0);
    vec4 r8 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xy = (_in_l3.xy + ps_c[1].xy);
    r1.xy = (_in_l3.xy + ps_c[0].xy);
    r2.xy = (_in_l3.xy + ps_c[2].xy);
    r3.xy = (_in_l3.xy + ps_c[3].xy);
    r4.xy = (_in_l3.xy + ps_c[4].xy);
    r5.xy = (_in_l3.xy + ps_c[5].xy);
    r6.xy = (_in_l3.xy + ps_c[6].xy);
    r7.xy = (_in_l3.xy + ps_c[7].xy);
    r8.xy = (_in_l3.xy + ps_c[8].xy);
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy)));
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r5.xy);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r6.xy);
    r7 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r7.xy)));
    r8 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r8.xy)));
    r0 = vec4((f16vec4(r0.xyzw) * f16vec4(ps_c[1].wwww)));
    r0 = vec4((f16vec4(ps_c[0].wwww) * f16vec4(r1.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[2].wwww) * f16vec4(r2.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[3].wwww) * f16vec4(r3.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[4].wwww) * f16vec4(r4.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[5].wwww) * f16vec4(r5.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[6].wwww) * f16vec4(r6.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[7].wwww) * f16vec4(r7.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[8].wwww) * f16vec4(r8.xyzw) + f16vec4(r0.xyzw)));
    r1.xy = (_in_l3.xy + ps_c[9].xy);
    r2.xy = (_in_l3.xy + ps_c[10].xy);
    r3.xy = (_in_l3.xy + ps_c[11].xy);
    r4.xy = (_in_l3.xy + ps_c[12].xy);
    r5.xy = (_in_l3.xy + ps_c[13].xy);
    r6.xy = (_in_l3.xy + ps_c[14].xy);
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy)));
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy)));
    r3 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy)));
    r4 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy)));
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r5.xy)));
    r6 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r6.xy)));
    r0 = vec4((f16vec4(ps_c[9].wwww) * f16vec4(r1.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[10].wwww) * f16vec4(r2.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[11].wwww) * f16vec4(r3.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[12].wwww) * f16vec4(r4.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[13].wwww) * f16vec4(r5.xyzw) + f16vec4(r0.xyzw)));
    r0 = vec4((f16vec4(ps_c[14].wwww) * f16vec4(r6.xyzw) + f16vec4(r0.xyzw)));
    oC0 = vec4(f16vec4(r0.xyzw));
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
