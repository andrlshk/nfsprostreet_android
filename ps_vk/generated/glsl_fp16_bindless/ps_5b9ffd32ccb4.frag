#version 450
// PS_5b9ffd32ccb4  profile=ps_3_0  mode=fp16  bindless=1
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

const vec4 _def_c9 = vec4(1.0, 0.0, 14.0, -0.5);
const vec4 _def_c10 = vec4(7.0, 0.100000001, 0.111111112, -0.100000001);
const vec4 _def_c11 = vec4(10.0, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c12 = vec4(0.300000012, 0.699999988, 1.5, 0.0);
const vec4 _def_c13 = vec4(-1.0, 0.0, 1.0, 0.5);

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
    vec4 oC0 = vec4(0.0);
    r0.x = clamp(_in_l4.z, float(0.0), float(1.0));
    r1.x = max(_def_c10.y, r0.x);
    r0.x = ((-(r1.x)) + _def_c9.x);
    r0.y = float((float16_t(r1.x) + float16_t(_def_c10.w)));
    r0.z = ps_rcp(_in_l7.w);
    r0.w = (_in_l7.z * r0.z + (-(ps_c[7].x)));
    r0.x = (ps_c[7].y * (-(r0.x)) + r0.w);
    r1 = _def_c13.xyzw;
    r2 = (ps_c[6].wwww * r1.yzyx + r1.wywy);
    r3.xy = ((-(_def_c9.ww)) * _in_l7.xy);
    r4.x = (r0.z * r3.x);
    r4.y = (r3.y * (-(r0.z)) + (-(_def_c9.w)));
    r2 = (r2.xyzw + r4.xyxy);
    r3.zw = (r4.xy + abs(_def_c9.wy));
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.xy);
    r5.z = r5.x;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.zw);
    r5.w = r2.x;
    r1 = (ps_c[6].wwww * r1.xyzy + r1.yzyz);
    r2.xy = (r3.xy * r0.zz + (-(_def_c9.ww)));
    r4.z = (r3.x * r0.z + (-(_def_c9.w)));
    r2.w = (-(r2.y));
    r0.zw = (r1.xy + r2.xw);
    r1.xy = (r1.zw + r2.xw);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r0.zw);
    r5.x = r6.x;
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r1.xy);
    r5.y = r1.x;
    r1 = ((-(r0.xxxx)) + r5.xyzw);
    r1 = mix(_def_c9.yyyy, _def_c9.xxxx, vec4(greaterThanEqual(r1.xyzw, vec4(0.0))));
    r0.z = dot(r1.xyzw, r1.xyzw);
    r2.z = ((-(r2.y)) + _def_c9.x);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.xz);
    r0.w = ((-(r0.x)) + r1.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c9.x) : (_def_c9.y));
    r0.z = (r0.z + r0.w);
    r1.xy = (r4.zy + ps_c[8].xx);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r1.xy);
    r2.xy = (r3.zw + (-(ps_c[8].xx)));
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r3.zw);
    r1.yz = r3.xx;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.xy);
    r1.w = r2.x;
    r1 = ((-(r0.xxxx)) + r1.xyzw);
    r1 = mix(_def_c9.yyyy, _def_c9.xxxx, vec4(greaterThanEqual(r1.xyzw, vec4(0.0))));
    r0.x = dot(r1.xyzw, r1.xyzw);
    r0.x = (r0.z + r0.x);
    r0.x = float((float16_t(r0.x) * float16_t(_def_c10.z) + float16_t(_in_l5.w)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(_def_c11.x)), float16_t(0.0), float16_t(1.0)));
    r0.x = float(clamp((float16_t(r0.x) * float16_t(r0.y)), float16_t(0.0), float16_t(1.0)));
    r0.y = float(dot(f16vec4(_in_l6.xyzw), f16vec4(_in_l6.xyzw)));
    r0.y = ps_rsq(r0.y);
    r0.yzw = vec3((f16vec3(r0.yyy) * f16vec3(_in_l6.xyz)));
    r1.xyz = vec3((f16vec3(r0.zwy) * f16vec3(_in_l5.zxy)));
    r1.xyz = vec3((f16vec3(_in_l5.yzx) * f16vec3(r0.wyz) + (-(f16vec3(r1.xyz)))));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l6.www)));
    r1.w = ps_pow(abs(_in_l5.z), _def_c9.z);
    r1.w = float(((-(float16_t(r1.w))) + float16_t(_def_c9.x)));
    r2.xy = _in_l4.xy;
    r3.xyz = (_def_c9.xxy * _in_l3.zwx);
    r3.w = ps_c[2].x;
    r2.zw = r3.zw;
    r3 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r3.xy, r3.w)));
    r4 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w)));
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy, r2.w)));
    r2.z = float(dot(f16vec3(r2.xyz), f16vec3(r2.xyz)));
    r2.z = ps_rsq(r2.z);
    r4.xy = vec2((f16vec2(r2.xy) * (-(f16vec2(r2.zz))) + f16vec2(r4.xy)));
    r2.xy = vec2((f16vec2(r2.xy) * f16vec2(r2.zz)));
    r2.xy = vec2((f16vec2(r1.ww) * f16vec2(r4.xy) + f16vec2(r2.xy)));
    r2.xy = vec2((f16vec2(r2.xy) + f16vec2(_def_c9.ww)));
    r2.xy = vec2((f16vec2(r2.xy) + f16vec2(r2.xy)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(r2.yyy)));
    r0.yzw = vec3((f16vec3(r2.xxx) * f16vec3(r0.yzw) + f16vec3(r1.xyz)));
    r1.x = float((dot(f16vec2(r2.xy), (-(f16vec2(r2.xy)))) + float16_t(_def_c9.x)));
    r1.x = ps_rsq(r1.x);
    r1.x = ps_rcp(r1.x);
    r0.yzw = vec3((f16vec3(r1.xxx) * f16vec3(_in_l5.xyz) + f16vec3(r0.yzw)));
    r1.xyz = vec3(ps_nrm16(f16vec3(r0.yzw)));
    r0.y = float(dot(f16vec3(r1.xyz), f16vec3(ps_c[1].xyz)));
    r0.z = ps_pow(abs(r1.z), _def_c10.x);
    r0.y = float((float16_t(r0.y) + float16_t(_def_c11.y)));
    r0.w = float((float16_t(r0.y) * float16_t(_def_c11.z)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(_def_c11.z) + float16_t(_def_c11.w)), float16_t(0.0), float16_t(1.0)));
    r1.x = float(max(float16_t(r0.w), float16_t(_def_c9.y)));
    r0.x = float((float16_t(r0.x) * float16_t(r1.x)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c12.x) + float16_t(_def_c12.y)));
    r1.xyz = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[5].xyz)));
    r0.xyw = vec3((f16vec3(ps_c[4].xyz) * f16vec3(r0.xxx) + f16vec3(r1.xyz)));
    r0.xyw = vec3((f16vec3(r1.xyz) * f16vec3(_def_c12.zzz) + f16vec3(r0.xyw)));
    r1.xyz = (_def_c9.xxy * _in_l3.xyx);
    r1.w = ps_c[2].x;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy, r1.w)));
    r2.xyz = vec3(mix(f16vec3(r3.xyz), f16vec3(r1.xyz), f16vec3(r0.zzz)));
    r1.xyz = vec3((f16vec3(r2.xyz) + f16vec3(_in_l0.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l0.www)));
    r0.xyz = vec3((f16vec3(r0.xyw) * f16vec3(r1.xyz)));
    r0.w = float((float16_t(_def_c9.x) + (-(float16_t(_in_l4.w)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[3].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l4.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[0].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    oC0.w = float(float16_t(_def_c9.x));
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
