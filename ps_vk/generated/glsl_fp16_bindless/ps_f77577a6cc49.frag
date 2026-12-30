#version 450
// PS_f77577a6cc49  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[12]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 2) in vec4 _in_l2;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c12 = vec4(1.0, 0.0, -1.29999995, -2.17000008);
const vec4 _def_c13 = vec4(-2.0, 1.0, 0.25, -0.5);
const vec4 _def_c14 = vec4(0.100000001, 0.850000024, 0.588235319, 7.69999981);
const vec4 _def_c15 = vec4(0.00425531901, 1.0, 3.70000005, 0.0700000003);
const vec4 _def_c16 = vec4(1.5, 0.5, 0.25, 0.0);
const vec4 _def_c17 = vec4(0.5, 0.400000006, 0.200000003, -1.79999995);
const vec4 _def_c18 = vec4(1.70000005, 1.0, 0.0, 0.0);
const vec4 _def_c19 = vec4(0.212500006, 0.715399981, 0.0720999986, 0.0);
const vec4 _def_c20 = vec4(-1.0, 0.0, 1.0, 20.0);
const ivec4 _def_i0 = ivec4(4, 0, 0, 0);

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
    vec4 r6 = vec4(0.0);
    f16vec4 r7 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l3.zw);
    r0.yz = (_def_c16.xx * _in_l3.zw);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r0.yz);
    r0.x = (r0.x + r1.x);
    r0.x = (r0.x * ps_c[11].x);
    r0.yz = dFdx(_in_l3.xy);
    r1.xy = dFdy(_in_l3.xy);
    r2.x = max(abs(r1.x), abs(r0.y));
    r2.y = max(abs(r0.z), abs(r1.y));
    r0.yz = (r2.xy * _def_c16.zz);
    r1.zw = _def_c12.yw;
    r2.xyz = _def_c12.yyy;
    r3.x = _def_c12.y;
    for (int _rep1 = 0; _rep1 < _def_i0.x; ++_rep1) {
        r3.xy = (r3.xx + _def_c13.yx);
        r1.xy = (r3.yy * r0.yz + _in_l3.xy);
        r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.xy, r1.w);
        r2.xyz = (r2.xyz + r4.xyz);
    }
    r0.yzw = (r2.xyz * _def_c13.zzz + _def_c13.www);
    r0.yzw = (r0.yzw + r0.yzw);
    r1.yzw = (r0.xxx * _def_c16.yyy + _in_l4.xyw);
    r0.x = ps_rcp(r1.w);
    r2.xyz = _in_l5.xyz;
    r3.xyz = (r2.yzx * _in_l7.zxy);
    r2.xyz = (_in_l7.yzx * r2.zxy + (-(r3.xyz)));
    r2.xyz = (r2.xyz * _in_l5.www);
    r2.xyz = (r0.zzz * r2.xyz);
    r2.xyz = (_in_l5.xyz * r0.yyy + r2.xyz);
    r0.yzw = (_in_l7.xyz * r0.www + r2.xyz);
    r1.x = (r0.y * _def_c16.y + r1.y);
    r1.xy = (r1.xz * r0.xx);
    r0.x = float((float16_t(ps_c[10].x) * float16_t(_in_l0.w)));
    r2.z = (ps_c[8].z + (-(_in_l6.z)));
    r2.xy = ps_c[8].xy;
    r3.xyz = (_in_l6.xyx * _def_c20.xxy + _def_c20.yyz);
    r2.xyz = (r2.xyz + r3.xyz);
    r1.z = dot(r2.xyz, r2.xyz);
    r1.z = ps_rsq(r1.z);
    r2.xyz = (r2.xyz * r1.zzz);
    r1.w = float(clamp(dot(f16vec3(r2.xyz), f16vec3(r0.yzw)), float16_t(0.0), float16_t(1.0)));
    r1.z = ps_rcp(r1.z);
    r1.z = clamp((r1.z * (-(_def_c15.x)) + _def_c15.y), float(0.0), float(1.0));
    r1.z = (r1.z * r1.z);
    r1.z = (r1.z * _def_c14.w);
    r2.w = clamp(dot(r2.xyz, (-(ps_c[4].xyz))), float(0.0), float(1.0));
    r3.w = ps_pow(r2.w, _def_c15.z);
    r1.z = (r1.z * r3.w);
    r1.w = float((float16_t(r1.w) + float16_t(_def_c15.w)));
    r1.w = float((float16_t(r1.z) * float16_t(r1.w)));
    r4.z = (ps_c[7].z + (-(_in_l6.z)));
    r4.xy = ps_c[7].xy;
    r3.xyz = (r3.xyz + r4.xyz);
    r2.w = dot(r3.xyz, r3.xyz);
    r2.w = ps_rsq(r2.w);
    r3.xyz = (r3.xyz * r2.www);
    r3.w = clamp(dot(r3.xyz, r0.yzw), float(0.0), float(1.0));
    r2.w = ps_rcp(r2.w);
    r2.w = clamp((r2.w * (-(_def_c15.x)) + _def_c15.y), float(0.0), float(1.0));
    r2.w = (r2.w * r2.w);
    r2.w = (r2.w * _def_c14.w);
    r4.x = clamp(dot(r3.xyz, (-(ps_c[3].xyz))), float(0.0), float(1.0));
    r5.x = ps_pow(r4.x, _def_c15.z);
    r2.w = (r2.w * r5.x);
    r3.w = (r3.w + _def_c15.w);
    r3.w = (r2.w * r3.w);
    r4.x = dot(r2.xyz, ps_c[6].xyz);
    r4.x = (r4.x + _def_c14.y);
    r4.y = (r4.x * _def_c14.z);
    r4.z = dot(r2.xyz, (-(ps_c[2].xyz)));
    r4.z = (r4.z + _def_c12.x);
    r4.x = (r4.z * _def_c16.y);
    r4 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r4.xy)));
    r4.xyz = vec3((f16vec3(r1.www) * f16vec3(r4.xyz)));
    r1.w = dot(r3.xyz, ps_c[5].xyz);
    r1.w = (r1.w + _def_c14.y);
    r5.y = (r1.w * _def_c14.z);
    r1.w = dot(r3.xyz, (-(ps_c[0].xyz)));
    r1.w = (r1.w + _def_c12.x);
    r5.x = (r1.w * _def_c16.y);
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r5.xy)));
    r4.xyz = vec3((f16vec3(r3.www) * f16vec3(r5.xyz) + f16vec3(r4.xyz)));
    r1.w = ps_pow(abs(r0.w), _def_c17.z);
    r4.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r1.www)));
    r1.w = (abs(r0.w) * r0.z);
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xy)));
    r6 = (_in_l3.xyxx * _def_c12.xxyy + _def_c12.yyyz);
    r6 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r6.xy, r6.w)));
    r0.x = float((float16_t(r0.x) * float16_t(r6.w)));
    r5.xyz = vec3((f16vec3(r5.xyz) * f16vec3(r0.xxx)));
    r7.xyz = (f16vec3(_in_l0.xyz) * f16vec3(_def_c17.xxx) + f16vec3(_def_c17.yyy));
    r1.xyw = vec3((f16vec3(r1.www) * r7.xyz + f16vec3(_in_l0.xyz)));
    r7.xyz = (f16vec3(r5.xyz) * f16vec3(_def_c18.xxx) + f16vec3(_def_c18.yyy));
    r1.xyw = vec3((f16vec3(r4.xyz) * r7.xyz + f16vec3(r1.xyw)));
    r0.x = float((float16_t(r6.w) + float16_t(_def_c17.y)));
    r0.x = float((float16_t(r5.w) * float16_t(r0.x)));
    r1.xyw = vec3((f16vec3(r0.xxx) * f16vec3(_def_c16.xxx) + f16vec3(r1.xyw)));
    r0.x = float(dot(f16vec3(_def_c19.xyz), f16vec3(r1.xyw)));
    r3.w = ps_rcp(r0.x);
    r4.x = float(max(float16_t(r0.x), float16_t(_def_c12.y)));
    r0.x = float(min((-(float16_t(_def_c17.w))), float16_t(r4.x)));
    r0.x = float((float16_t(r3.w) * float16_t(r0.x)));
    r1.xyw = vec3((f16vec3(r1.xyw) * f16vec3(r0.xxx)));
    r1.xyw = vec3((f16vec3(r1.xyw) * f16vec3(r6.xyz) + f16vec3(r5.xyz)));
    r4.xyz = vec3(f16vec3(_in_l6.xyz));
    r4.xyz = vec3(((-(f16vec3(r4.xyz))) + f16vec3(_in_l8.xyz)));
    r0.x = float(dot(f16vec3(r4.xyz), f16vec3(r4.xyz)));
    r0.x = ps_rsq(r0.x);
    r2.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r0.xxx) + f16vec3(r2.xyz)));
    r5.xyz = vec3(ps_nrm16(f16vec3(r2.xyz)));
    r2.x = float(dot(f16vec3(r0.yzw), f16vec3(r5.xyz)));
    r3.w = ps_pow(r2.x, _def_c20.w);
    r2.x = float((float16_t(r3.w) * float16_t(_def_c14.x)));
    r1.z = float((float16_t(r1.z) * float16_t(r2.x)));
    r2.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r0.xxx) + f16vec3(r3.xyz)));
    r3.xyz = vec3(ps_nrm16(f16vec3(r2.xyz)));
    r0.x = float(dot(f16vec3(r0.yzw), f16vec3(r3.xyz)));
    r2.x = ps_pow(r0.x, _def_c20.w);
    r0.x = float((float16_t(r2.x) * float16_t(_def_c14.x)));
    r0.x = float(clamp((float16_t(r2.w) * float16_t(r0.x) + float16_t(r1.z)), float16_t(0.0), float16_t(1.0)));
    r0.xyz = vec3((f16vec3(r1.xyw) + f16vec3(r0.xxx)));
    r0.w = float((float16_t(_def_c12.x) + (-(float16_t(_in_l2.x)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[9].xyz)));
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l2.xxx) + f16vec3(r1.xyz)));
    oC0.w = float(float16_t(_def_c12.x));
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
