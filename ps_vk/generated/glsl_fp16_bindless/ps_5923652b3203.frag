#version 450
// PS_5923652b3203  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[14]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c14 = vec4(0.00999999978, -1.0, 0.0, 1.0);
const vec4 _def_c15 = vec4(0.5, 0.0, 0.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}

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
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r5.xy)));
    r6 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r6.xy)));
    r7 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r7.xy)));
    r8 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r8.xy)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(ps_c[1].www)));
    r0.xyz = vec3((f16vec3(ps_c[0].www) * f16vec3(r1.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[2].www) * f16vec3(r2.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[3].www) * f16vec3(r3.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[4].www) * f16vec3(r4.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[5].www) * f16vec3(r5.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[6].www) * f16vec3(r6.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[7].www) * f16vec3(r7.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[8].www) * f16vec3(r8.xyz) + f16vec3(r0.xyz)));
    r1.xy = (_in_l3.xy + ps_c[9].xy);
    r2.xy = (_in_l3.xy + ps_c[10].xy);
    r3.xy = (_in_l3.xy + ps_c[11].xy);
    r4.xy = (_in_l3.xy + ps_c[12].xy);
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy)));
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy)));
    r3 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy)));
    r4 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy)));
    r0.xyz = vec3((f16vec3(ps_c[9].www) * f16vec3(r1.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[10].www) * f16vec3(r2.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[11].www) * f16vec3(r3.xyz) + f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[12].www) * f16vec3(r4.xyz) + f16vec3(r0.xyz)));
    r1.xyz = vec3(((-(f16vec3(r0.xyz))) + f16vec3(ps_c[13].xxx)));
    r2.xyz = vec3(max(f16vec3(_def_c14.xxx), f16vec3(r1.xyz)));
    r1.x = ps_rcp(r2.x);
    r1.y = ps_rcp(r2.y);
    r1.z = ps_rcp(r2.z);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r1.x = float(max(float16_t(r0.x), float16_t(r0.y)));
    r2.x = float(max(float16_t(r1.x), float16_t(r0.z)));
    r0.w = float((float16_t(r2.x) + float16_t(_def_c14.y)));
    r1.x = float(max(float16_t(r0.w), float16_t(_def_c14.z)));
    r0.w = float((float16_t(r1.x) + float16_t(_def_c14.w)));
    r1.x = float((float16_t(r1.x) + float16_t(r1.x)));
    r0.w = ps_rcp(r0.w);
    r0.w = float((float16_t(r1.x) * float16_t(r0.w)));
    r1.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_def_c15.xxx) + f16vec3(r1.xyz)));
    r0.w = float(float16_t(_def_c14.z));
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
