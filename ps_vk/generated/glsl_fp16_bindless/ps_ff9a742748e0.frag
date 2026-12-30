#version 450
// PS_ff9a742748e0  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[9]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c9 = vec4(0.0, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c10 = vec4(0.300000012, 0.699999988, 1.5, 1.70000005);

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
f16vec3 ps_nrm16(f16vec3 v) {
    float d = dot(vec3(v), vec3(v));
    return f16vec3((d > 0.0) ? (vec3(v) * inversesqrt(d)) : vec3(0.0));
}

void main() {
    f16vec4 r0 = f16vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    f16vec4 r3 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xyz = (f16vec3(_in_l4.yyy) * f16vec3(ps_c[1].xyz));
    r0.xyz = (f16vec3(ps_c[0].xyz) * f16vec3(_in_l4.xxx) + r0.xyz);
    r0.xyz = (f16vec3(ps_c[2].xyz) * f16vec3(_in_l4.zzz) + r0.xyz);
    r1.xyz = vec3(ps_nrm16(r0.xyz));
    r0.x = dot(f16vec3(r1.xyz), f16vec3(ps_c[8].xyz));
    r0.x = (r0.x + float16_t(_def_c9.y));
    r0.y = (r0.x * float16_t(_def_c9.z));
    r0.x = clamp((r0.x * float16_t(_def_c9.z) + float16_t(_def_c9.w)), float16_t(0.0), float16_t(1.0));
    r1.x = float(max(r0.y, float16_t(_def_c9.x)));
    r0.x = (r0.x * float16_t(_def_c10.x) + float16_t(_def_c10.y));
    r0.xyz = (r0.xxx * f16vec3(ps_c[6].xyz));
    r1.xyz = vec3((f16vec3(ps_c[5].xyz) * f16vec3(r1.xxx) + r0.xyz));
    r0.xyz = (r0.xyz * f16vec3(_def_c10.zzz) + f16vec3(r1.xyz));
    r1.xy = _in_l3.xy;
    r1.z = _def_c9.x;
    r1.w = ps_c[4].x;
    r2.zw = r1.zw;
    r2.x = _in_l3.z;
    r2.y = _in_l3.w;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy, r1.w)));
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r2.xy, r2.w)));
    r0.xyz = (r0.xyz * f16vec3(r1.xyz));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(r2.xyz)));
    r3.w = (float16_t(r1.w) * float16_t(_in_l0.y));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_def_c10.www)));
    r0.xyz = (f16vec3(r2.www) * r0.xyz + f16vec3(r1.xyz));
    r0.w = (float16_t(r2.w) * float16_t(_in_l0.z) + (-(float16_t(r2.w))));
    r0.w = (r0.w + float16_t(_def_c9.w));
    r1.x = float(((-(r0.w)) + float16_t(_def_c9.w)));
    r1.xyz = vec3((f16vec3(r1.xxx) * f16vec3(ps_c[7].xyz)));
    r0.xyz = (r0.xyz * r0.www + f16vec3(r1.xyz));
    r1.xyz = vec3((r0.xyz + f16vec3(ps_c[3].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    r3.xyz = (r0.xyz * f16vec3(r2.xyz));
    oC0 = vec4(r3.xyzw);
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
