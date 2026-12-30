#version 450
// PS_ef8d00f2d8d2  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[11]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c11 = vec4(0.0, -0.75, -0.5, 0.200000003);
const vec4 _def_c12 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c13 = vec4(1.5, 0.0, 0.0, 0.0);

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
    f16vec4 r1 = f16vec4(0.0);
    vec4 r2 = vec4(0.0);
    f16vec4 r3 = f16vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 r6 = vec4(0.0);
    f16vec4 r7 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.w = float(dot(f16vec3(_in_l5.xyz), f16vec3(_in_l5.xyz)));
    r0.x = ps_rsq(r0.w);
    r0.xyz = vec3((f16vec3(_in_l5.xyz) * f16vec3(r0.xxx) + f16vec3(ps_c[3].xyz)));
    r1.xyz = ps_nrm16(f16vec3(r0.xyz));
    r0.xyz = vec3(ps_nrm16(f16vec3(_in_l6.xyz)));
    r2.xyz = vec3(ps_nrm16(f16vec3(_in_l4.xyz)));
    r3.xyz = (f16vec3(r0.yzx) * f16vec3(r2.zxy));
    r3.xyz = (f16vec3(r2.yzx) * f16vec3(r0.zxy) + (-(r3.xyz)));
    r3.xyz = (r3.xyz * f16vec3(_in_l6.www));
    r4.w = ps_c[6].x;
    r4.xy = _in_l3.xy;
    r4.z = _def_c11.x;
    r5.xyz = r4.xyz;
    r5.w = _def_c11.y;
    r6.x = _in_l3.z;
    r6.y = _in_l3.w;
    r7 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r4.xy, r4.w));
    r4 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy, r4.w)));
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r5.xy, r5.w)));
    r6 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r6.xy)));
    r6.yzw = vec3((r7.zyx + f16vec3(_def_c11.zzz)));
    r6.yzw = vec3((f16vec3(r6.yzw) + f16vec3(r6.yzw)));
    r3.xyz = (r3.xyz * f16vec3(r6.zzz));
    r0.xyz = vec3((f16vec3(r6.www) * f16vec3(r0.xyz) + r3.xyz));
    r0.xyz = vec3((f16vec3(r6.yyy) * f16vec3(r2.xyz) + f16vec3(r0.xyz)));
    r2.xyz = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[1].xyz)));
    r2.xyz = vec3((f16vec3(ps_c[0].xyz) * f16vec3(r0.xxx) + f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[2].xyz) * f16vec3(r0.zzz) + f16vec3(r2.xyz)));
    r2.xyz = vec3(ps_nrm16(f16vec3(r0.xyz)));
    r2.w = float(clamp(dot(r1.xyz, f16vec3(r2.xyz)), float16_t(0.0), float16_t(1.0)));
    r5.w = float(dot(f16vec3(r2.xyz), f16vec3(ps_c[3].xyz)));
    r0.x = ps_pow(r2.w, ps_c[9].x);
    r0.yzw = vec3((f16vec3(r5.zyx) * f16vec3(ps_c[4].zyx)));
    r0.xyz = vec3((f16vec3(r0.xxx) * f16vec3(r0.wzy)));
    r0.w = float((float16_t(r5.w) + float16_t(_def_c11.w)));
    r1.x = (float16_t(r0.w) * float16_t(_def_c12.x));
    r0.w = float(clamp((float16_t(r0.w) * float16_t(_def_c12.x) + float16_t(_def_c12.y)), float16_t(0.0), float16_t(1.0)));
    r2.x = float(max(r1.x, float16_t(_def_c11.x)));
    r0.w = float((float16_t(r0.w) * float16_t(_def_c12.z) + float16_t(_def_c12.w)));
    r1.xyz = (f16vec3(r0.www) * f16vec3(ps_c[8].xyz));
    r2.xyz = vec3((f16vec3(ps_c[7].xyz) * f16vec3(r2.xxx) + r1.xyz));
    r1.xyz = (r1.xyz * f16vec3(_def_c13.xxx) + f16vec3(r2.xyz));
    r2.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r6.xxx)));
    r3.w = (float16_t(r4.w) * float16_t(_in_l0.y));
    r4.xyz = vec3((f16vec3(r2.xyz) * (-(r1.xyz)) + f16vec3(_def_c12.yyy)));
    r1.xyz = (r1.xyz * f16vec3(r2.xyz));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r4.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r6.xxx) + r1.xyz));
    r0.w = float(((-(float16_t(_in_l0.z))) + float16_t(_def_c12.y)));
    r1.xyz = (f16vec3(r0.www) * f16vec3(ps_c[10].xyz));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l0.zzz) + r1.xyz));
    r1.xyz = (f16vec3(r0.xyz) + f16vec3(ps_c[5].xxx));
    r2.x = ps_rcp(float(r1.x));
    r2.y = ps_rcp(float(r1.y));
    r2.z = ps_rcp(float(r1.z));
    r3.xyz = (f16vec3(r0.xyz) * f16vec3(r2.xyz));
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
