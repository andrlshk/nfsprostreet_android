#version 450
// PS_53ab1c103a2e  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[6]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c6 = vec4(1.0, 0.0, 0.100000001, 0.5);
const vec4 _def_c7 = vec4(0.200000003, 0.833333313, 1.0, 1.5);
const vec4 _def_c8 = vec4(0.300000012, 0.699999988, 0.0, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.xyz = (_def_c6.xxy * _in_l3.xyx);
    r0.w = ps_c[3].x;
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r0.xy, r0.w)));
    oC0.w = float((float16_t(r0.w) * float16_t(_in_l0.y)));
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l3.zw);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xxx)));
    r0.w = clamp(_in_l0.w, float(0.0), float(1.0));
    r1.x = max(_def_c6.z, r0.w);
    r0.w = ((-(r1.x)) + _def_c6.x);
    r1.x = ps_rcp(_in_l4.w);
    r1.y = (_in_l4.z * r1.x + (-(ps_c[5].x)));
    r0.w = (ps_c[5].y * (-(r0.w)) + r1.y);
    r1.yz = (_def_c6.ww * _in_l4.xy);
    r1.xy = (r1.yz * r1.xx + _def_c6.ww);
    r1.z = ((-(r1.y)) + _def_c6.x);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xz);
    r0.w = ((-(r0.w)) + r1.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c6.x) : (_def_c6.y));
    r0.w = (r0.w + _in_l5.x);
    r1.x = float((float16_t(_def_c7.x) + float16_t(_in_l0.w)));
    r1.y = float((float16_t(r1.x) * float16_t(_def_c7.y)));
    r1.x = float(clamp((float16_t(r1.x) * float16_t(_def_c7.y) + float16_t(_def_c7.z)), float16_t(0.0), float16_t(1.0)));
    r2.x = float(max(float16_t(r1.y), float16_t(_def_c6.y)));
    r0.w = float((float16_t(r0.w) * float16_t(r2.x)));
    r1.x = float((float16_t(r1.x) * float16_t(_def_c8.x) + float16_t(_def_c8.y)));
    r1.xyz = vec3((f16vec3(r1.xxx) * f16vec3(ps_c[2].xyz)));
    r2.xyz = vec3((f16vec3(ps_c[1].xyz) * f16vec3(r0.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_def_c7.www) + f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r0.w = float((float16_t(_def_c6.x) + (-(float16_t(_in_l0.z)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[4].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l0.zzz) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[0].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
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
