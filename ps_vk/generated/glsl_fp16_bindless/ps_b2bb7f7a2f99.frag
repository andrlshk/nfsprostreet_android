#version 450
// PS_b2bb7f7a2f99  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[3]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 1) in vec4 _in_l1;
layout(location = 3) in vec4 _in_l3;
layout(location = 5) in vec4 _in_l5;
layout(location = 7) in vec4 _in_l7;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c3 = vec4(2.0, -1.0, 10.0, 0.400000006);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}
float ps_rsq(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? 0.0 : inversesqrt(ax);
#else
    return inversesqrt(ax);
#endif
}
float ps_pow(float b, float e) {
    float ab = abs(b);
#if PS_VK_SAFE_MATH
    if (ab == 0.0) return (e == 0.0) ? 1.0 : 0.0;
#endif
    return pow(ab, e);
}
f16vec3 ps_nrm16(f16vec3 v) {
    float d = dot(vec3(v), vec3(v));
    return f16vec3((d > 0.0) ? (vec3(v) * inversesqrt(d)) : vec3(0.0));
}

void main() {
    f16vec4 r0 = f16vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy));
    r1 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy));
    r0.xyz = (r0.xyz * f16vec3(_def_c3.xxx) + f16vec3(_def_c3.yyy));
    r0.xyz = (r0.xyz * f16vec3(ps_c[1].xxx));
    r2.xyz = vec3(ps_nrm16(f16vec3(_in_l7.xyz)));
    r0.w = clamp(dot(r0.xyz, f16vec3(r2.xyz)), float16_t(0.0), float16_t(1.0));
    r2.x = ps_pow(float(r0.w), _def_c3.z);
    r0.w = float16_t(_def_c3.w);
    r2.xyz = vec3((f16vec3(r2.xxx) * r0.www + f16vec3(ps_c[2].xyz)));
    r3.xyz = vec3(ps_nrm16(f16vec3(_in_l5.xyz)));
    r2.w = float(clamp(dot(r0.xyz, f16vec3(r3.xyz)), float16_t(0.0), float16_t(1.0)));
    r0.xyz = (f16vec3(r2.www) * f16vec3(_in_l1.xyz) + f16vec3(r2.xyz));
    r1 = (r1.xyzw * f16vec4(_in_l0.xyzw));
    r2.xyz = vec3((r0.xyz * r1.xyz));
    r0.xyz = (r1.xyz * r0.xyz + f16vec3(ps_c[0].xxx));
    r3.x = ps_rcp(float(r0.x));
    r3.y = ps_rcp(float(r0.y));
    r3.z = ps_rcp(float(r0.z));
    r1.xyz = (f16vec3(r2.xyz) * f16vec3(r3.xyz));
    oC0 = vec4(r1.xyzw);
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
