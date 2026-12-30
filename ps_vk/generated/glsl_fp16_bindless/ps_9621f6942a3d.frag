#version 450
// PS_9621f6942a3d  profile=ps_3_0  mode=fp16  bindless=1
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
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c9 = vec4(1.0, 0.0, -1.0, -3.0);
const vec4 _def_c10 = vec4(1.0, 0.0, -4.0, 0.100000001);
const vec4 _def_c11 = vec4(0.200000003, 10.0, 0.699999988, 0.800000012);
const vec4 _def_c12 = vec4(0.300000012, 0.589999974, 0.109999999, 0.833333313);
const vec4 _def_c13 = vec4(1.5, -0.959999979, 1.0, 0.0500000007);
const vec4 _def_c14 = vec4(0.5, 0.0, 1.0, -1.0);
const vec4 _def_c15 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);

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
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = (_in_l3.xyxx * _def_c9.xxyy + _def_c9.yyyz);
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy, r0.w)));
    oC0.w = float((float16_t(r0.w) * float16_t(_in_l0.y)));
    r1.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_def_c11.zzz)));
    r2 = (_in_l3.zwxz * _def_c9.xxyy + _def_c9.yyyw);
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r2.xy, r2.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * (-(f16vec3(_def_c11.zzz))) + f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(r2.www) * f16vec3(r0.xyz) + f16vec3(r1.xyz)));
    r1.xyz = vec3(((-(f16vec3(r0.xyz))) + f16vec3(_def_c9.xxx)));
    r2 = (_in_l4.xyxx * _def_c10.xxyy + _def_c10.yyyz);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w);
    r3.xyz = vec3(((-(f16vec3(r2.xyz))) + f16vec3(_def_c9.xxx)));
    r3.xyz = vec3((f16vec3(r3.xyz) + f16vec3(r3.xyz)));
    r1.xyz = vec3((f16vec3(r3.xyz) * (-(f16vec3(r1.xyz))) + f16vec3(_def_c9.xxx)));
    r3.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    r3.xyz = vec3((f16vec3(r3.xyz) + f16vec3(r3.xyz)));
    r1.w = float(dot(f16vec3(r2.xyz), f16vec3(_def_c12.xyz)));
    r1.w = float((float16_t(r1.w) + (-(float16_t(_def_c14.x)))));
    r1.xyz = vec3(mix(f16vec3(r3.xyz), f16vec3(r1.xyz), f16vec3(greaterThanEqual(f16vec3(r1.www), f16vec3(0.0)))));
    r3.xyz = vec3(mix(f16vec3(r0.xyz), f16vec3(r1.xyz), f16vec3(r2.www)));
    r0.xyz = vec3((f16vec3(r3.xyz) * f16vec3(_in_l0.xxx)));
    r1 = _def_c14.xyzw;
    r1 = (ps_c[7].wwww * r1.yzyw + r1.xyxy);
    r2.xy = (_def_c14.xx * _in_l7.xy);
    r2.z = ps_rcp(_in_l7.w);
    r3.x = (r2.x * r2.z);
    r3.y = (r2.y * (-(r2.z)) + _def_c14.x);
    r4.xy = (r2.xy * r2.zz + _def_c14.xx);
    r2.x = (_in_l7.z * r2.z + (-(ps_c[8].x)));
    r1 = (r1.xyzw + r3.xyxy);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.xy);
    r3.z = r3.x;
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.zw);
    r3.w = r1.x;
    r1.x = clamp(_in_l5.w, float(0.0), float(1.0));
    r2.y = max(_def_c10.w, r1.x);
    r1.x = ((-(r2.y)) + _def_c9.x);
    r1.y = float((float16_t(r2.y) + (-(float16_t(_def_c10.w)))));
    r1.x = (ps_c[8].y * (-(r1.x)) + r2.x);
    r4.w = (-(r4.y));
    r2.xyz = _def_c9.xyz;
    r2 = (ps_c[7].wwww * r2.zyxy + r2.yxyx);
    r1.zw = (r4.xw + r2.xy);
    r2.xy = (r4.xw + r2.zw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.zw);
    r3.x = r5.x;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy);
    r3.y = r2.x;
    r2 = (r3.xyzw + (-(r1.xxxx)));
    r2 = mix(_def_c9.yyyy, _def_c9.xxxx, vec4(greaterThanEqual(r2.xyzw, vec4(0.0))));
    r1.z = dot(r2.xyzw, r2.xyzw);
    r4.z = ((-(r4.y)) + _def_c9.x);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r4.xz);
    r1.x = ((-(r1.x)) + r2.x);
    r1.x = ((r1.x >= float(0.0)) ? (_def_c9.x) : (_def_c9.y));
    r1.x = (r1.z + r1.x);
    r1.x = float((float16_t(r1.x) * float16_t(_def_c11.x) + float16_t(_in_l4.z)));
    r1.y = float(clamp((float16_t(r1.y) * float16_t(_def_c11.y)), float16_t(0.0), float16_t(1.0)));
    r1.x = float(clamp((float16_t(r1.x) * float16_t(r1.y)), float16_t(0.0), float16_t(1.0)));
    r1.y = float((float16_t(r1.x) * float16_t(_def_c11.w) + float16_t(_def_c11.x)));
    r0.w = float((float16_t(r0.w) * float16_t(r1.x)));
    r1.x = float((float16_t(_def_c11.x) + float16_t(_in_l5.w)));
    r1.z = float((float16_t(r1.x) * float16_t(_def_c12.w)));
    r1.x = float(clamp((float16_t(r1.x) * float16_t(_def_c15.x) + float16_t(_def_c15.y)), float16_t(0.0), float16_t(1.0)));
    r2.x = float(max(float16_t(r1.z), float16_t(_def_c9.y)));
    r1.y = float((float16_t(r1.y) * float16_t(r2.x)));
    r1.x = float((float16_t(r1.x) * float16_t(_def_c15.z) + float16_t(_def_c15.w)));
    r1.xzw = vec3((f16vec3(r1.xxx) * f16vec3(ps_c[4].xyz)));
    r2.xyz = vec3((f16vec3(ps_c[3].xyz) * f16vec3(r1.yyy) + f16vec3(r1.xzw)));
    r1.xyz = vec3((f16vec3(r1.xzw) * f16vec3(_def_c13.xxx) + f16vec3(r2.xyz)));
    r1.w = float(dot(f16vec3(_in_l6.xyz), f16vec3(_in_l6.xyz)));
    r1.w = ps_rsq(r1.w);
    r2.xyz = vec3((f16vec3(_in_l6.xyz) * f16vec3(r1.www) + f16vec3(ps_c[1].xyz)));
    r3.xyz = vec3(ps_nrm16(f16vec3(r2.xyz)));
    r1.w = float(clamp(dot(f16vec3(r3.xyz), f16vec3(_in_l5.xyz)), float16_t(0.0), float16_t(1.0)));
    r2.x = ps_pow(r1.w, ps_c[6].y);
    r2.x = float((float16_t(r2.x) * float16_t(_def_c13.y) + float16_t(_def_c13.z)));
    r2.x = ps_rcp(r2.x);
    r2.x = float((float16_t(r2.x) * float16_t(_def_c13.w)));
    r2.x = float((float16_t(r2.x) * float16_t(r2.x)));
    r1.w = float((float16_t(r1.w) * float16_t(r2.x)));
    r2.xyz = vec3((f16vec3(r1.www) * f16vec3(ps_c[5].xyz)));
    r2.xyz = vec3((f16vec3(r2.xyz) * f16vec3(ps_c[5].www)));
    r2.xyz = vec3((f16vec3(r0.www) * f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz) + f16vec3(r2.xyz)));
    r0.w = float((float16_t(_def_c9.x) + (-(float16_t(_in_l0.z)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[2].xyz)));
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
