#version 450
// PS_2fb9ed824941  profile=ps_2_0  mode=fp16  bindless=1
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
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c8 = vec4(0.00999999978, 1.79999995, 1.0, 0.400000006);
const vec4 _def_c9 = vec4(0.0, 0.0, 0.0, 0.0);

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
float ps_log(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? -3.4028234e38 : log2(ax);
#else
    return log2(ax);
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    f16vec4 r2 = f16vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    f16vec4 r5 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy)));
    r1 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy));
    r0.w = float((float16_t(_in_l3.y) + (-(float16_t(ps_c[4].y)))));
    r2.w = float16_t(ps_c[4].y);
    r2.y = (float16_t(r0.w) * (-(float16_t(ps_c[0].x))) + r2.w);
    r2.x = float16_t(_in_l3.x);
    r2.xy = ((-(r2.xy)) + f16vec2(ps_c[4].xy));
    r0.w = float((dot(r2.xy, r2.xy) + float16_t(_def_c9.x)));
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r2.x = min(float16_t(ps_c[4].z), float16_t(r0.w));
    r0.w = float(((-(r2.x)) + float16_t(ps_c[4].z)));
    r2.z = float16_t(_def_c8.z);
    r2.x = (float16_t(r0.w) * (-(float16_t(ps_c[1].x))) + r2.z);
    r0.w = float((float16_t(r0.w) * float16_t(ps_c[1].x)));
    r3.xyz = vec3(f16vec3(ps_c[2].xyz));
    r2.xyz = (r2.xxx * f16vec3(r3.xyz) + f16vec3(ps_c[5].xyz));
    r3.x = ps_log(r0.x);
    r3.y = ps_log(r0.y);
    r3.z = ps_log(r0.z);
    r0.xyz = vec3((f16vec3(r3.xyz) * f16vec3(_def_c8.yyy)));
    r3.x = exp2(r0.x);
    r3.y = exp2(r0.y);
    r3.z = exp2(r0.z);
    r0.xyz = vec3((f16vec3(r3.xyz) * f16vec3(ps_c[7].xxx)));
    r3.xyz = vec3(clamp((f16vec3(r0.xyz) + f16vec3(r0.xyz)), f16vec3(0.0), f16vec3(1.0)));
    r3.xyz = vec3(((-(f16vec3(r3.xyz))) + f16vec3(_def_c8.zzz)));
    r4.xyz = vec3(((-(r1.xyz)) + f16vec3(ps_c[3].xxx)));
    r5.xyz = max(f16vec3(_def_c8.xxx), f16vec3(r4.xyz));
    r4.x = ps_rcp(float(r5.x));
    r4.y = ps_rcp(float(r5.y));
    r4.z = ps_rcp(float(r5.z));
    r4.xyz = vec3(clamp((r1.xyz * f16vec3(r4.xyz)), f16vec3(0.0), f16vec3(1.0)));
    r4.xyz = vec3(((-(f16vec3(r4.xyz))) + f16vec3(_def_c8.zzz)));
    r3.xyz = vec3((f16vec3(r3.xyz) * (-(f16vec3(r4.xyz))) + f16vec3(_def_c8.zzz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_def_c8.www) + f16vec3(r3.xyz)));
    r3.xyz = vec3(mix(f16vec3(r0.xyz), f16vec3(ps_c[6].xyz), f16vec3(ps_c[6].www)));
    r0.xyz = vec3((r2.xyz * f16vec3(ps_c[4].www) + (-(f16vec3(r3.xyz)))));
    r0.xyz = vec3((f16vec3(r0.www) * f16vec3(r0.xyz) + f16vec3(r3.xyz)));
    r1.xyz = (f16vec3(r0.www) * f16vec3(r3.xyz) + f16vec3(r0.xyz));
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
