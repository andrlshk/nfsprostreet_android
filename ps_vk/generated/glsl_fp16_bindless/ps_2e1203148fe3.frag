#version 450
// PS_2e1203148fe3  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[6]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c6 = vec4(0.0, 1.0, -0.5, 0.200000003);
const vec4 _def_c7 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c8 = vec4(2.5, 0.0, 0.0, 0.0);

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
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    f16vec4 r3 = f16vec4(0.0);
    vec4 r4 = vec4(0.0);
    f16vec4 r5 = f16vec4(0.0);
    f16vec4 r6 = f16vec4(0.0);
    f16vec4 r7 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xyz = dFdy(_in_l6.xyz);
    r1.x = float(float16_t(r0.z));
    r2.xyz = dFdx(_in_l6.xyz);
    r3.xyz = (f16vec3(r0.yzx) * f16vec3(r2.zxy));
    r3.xyz = (f16vec3(r2.yzx) * f16vec3(r0.zxy) + (-(r3.xyz)));
    r0.w = float(r3.y);
    r2.w = float(float16_t(r0.w));
    r1.y = float(r3.z);
    r1.zw = vec2((f16vec2(r1.xy) * f16vec2(r2.wy)));
    r3.w = float16_t(r2.z);
    r1.zw = vec2((f16vec2(r0.yw) * r3.zw + (-(f16vec2(r1.zw)))));
    r0.z = float(dot(r3.xyz, r3.xyz));
    r0.z = ps_rcp(r0.z);
    r1.zw = vec2((f16vec2(r1.zw) * f16vec2(r0.zz)));
    r4.xy = dFdx(_in_l4.xy);
    r5.x = (dot(f16vec2(r1.zw), f16vec2(r4.xx)) + float16_t(_def_c6.x));
    r6.x = (dot(f16vec2(r1.zw), f16vec2(r4.yy)) + float16_t(_def_c6.x));
    r7.z = float16_t(r0.x);
    r7.x = r3.x;
    r1.zw = vec2((r3.zw * r7.zx));
    r7.y = float16_t(r2.x);
    r1.xy = vec2((f16vec2(r1.xy) * r7.xy + (-(f16vec2(r1.zw)))));
    r0.xy = vec2((f16vec2(r0.yw) * r7.xy));
    r0.xy = vec2((r7.zx * f16vec2(r2.wy) + (-(f16vec2(r0.xy)))));
    r1.xy = vec2((f16vec2(r0.zz) * f16vec2(r1.xy)));
    r0.xy = vec2((f16vec2(r0.zz) * f16vec2(r0.xy)));
    r5.y = (dot(f16vec2(r1.xy), f16vec2(r4.xx)) + float16_t(_def_c6.x));
    r6.y = (dot(f16vec2(r1.xy), f16vec2(r4.yy)) + float16_t(_def_c6.x));
    r5.z = (dot(f16vec2(r0.xy), f16vec2(r4.xx)) + float16_t(_def_c6.x));
    r6.z = (dot(f16vec2(r0.xy), f16vec2(r4.yy)) + float16_t(_def_c6.x));
    r0.x = float(dot(r5.xyz, r5.xyz));
    r0.x = ps_rsq(r0.x);
    r0.x = ps_rcp(r0.x);
    r0.y = float(dot(r6.xyz, r6.xyz));
    r0.y = ps_rsq(r0.y);
    r0.y = ps_rcp(r0.y);
    r1.x = float(max(float16_t(r0.x), float16_t(r0.y)));
    r0.x = ps_rcp(r1.x);
    r0.yzw = vec3((r5.xyz * f16vec3(r0.xxx)));
    r1.xyz = vec3((r6.xyz * f16vec3(r0.xxx)));
    r2 = (_in_l4.xyxx * _def_c6.yyxx + _def_c6.xxxz);
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r2.xy, r2.w)));
    r2.xy = vec2((f16vec2(r2.xy) + f16vec2(_def_c6.zz)));
    r2.xy = vec2((f16vec2(r2.xy) + f16vec2(r2.xy)));
    r3.xyz = (f16vec3(r1.xyz) * f16vec3(r2.yyy));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(ps_c[1].yyy)));
    r3.xyz = (f16vec3(r2.xxx) * f16vec3(r0.yzw) + r3.xyz);
    r0.xyz = vec3((f16vec3(ps_c[1].xxx) * f16vec3(r0.yzw) + f16vec3(r1.xyz)));
    r0.w = float((dot(f16vec2(r2.xy), (-(f16vec2(r2.xy)))) + float16_t(_def_c6.y)));
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(_in_l3.xyz) + r3.xyz));
    r2.xyz = vec3(ps_nrm16(f16vec3(r1.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[1].zzz) * f16vec3(_in_l3.xyz) + f16vec3(r0.xyz)));
    r1.xyz = vec3(ps_nrm16(f16vec3(r0.xyz)));
    r0.x = float(dot(f16vec3(r2.xyz), f16vec3(r1.xyz)));
    r0.x = float((float16_t(r0.x) + float16_t(_def_c6.w)));
    r0.y = float(clamp((float16_t(r0.x) * float16_t(_def_c7.x) + float16_t(_def_c7.y)), float16_t(0.0), float16_t(1.0)));
    r0.x = float((float16_t(r0.x) * float16_t(_def_c7.x)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c7.z) + float16_t(_def_c7.w)));
    r0.yzw = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[5].xyz)));
    r0.yzw = vec3((f16vec3(r0.yzw) * f16vec3(_def_c8.xxx)));
    r1.x = float(max(float16_t(r0.x), float16_t(_def_c6.x)));
    r0.xyz = vec3((f16vec3(ps_c[4].xyz) * f16vec3(r1.xxx) + f16vec3(r0.yzw)));
    r1.xyz = (_def_c6.yyx * _in_l4.xyx);
    r1.w = ps_c[2].x;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy, r1.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r0.w = float((float16_t(_def_c6.y) + (-(float16_t(_in_l7.x)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[3].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l7.xxx) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[0].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    oC0.w = float(float16_t(_def_c6.y));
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
