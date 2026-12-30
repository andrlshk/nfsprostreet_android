#version 450
// PS_341e8a96cb71  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[33]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c33 = vec4(1.0, 0.0, -1.0, -0.5);
const vec4 _def_c34 = vec4(100.0, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c35 = vec4(0.300000012, 0.699999988, 1.5, 2.0);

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
    f16vec4 r4 = f16vec4(0.0);
    vec4 r5 = vec4(0.0);
    f16vec4 r6 = f16vec4(0.0);
    f16vec4 r7 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.x = float(dot(f16vec4(_in_l5.xyzw), f16vec4(_in_l5.xyzw)));
    r0.x = ps_rsq(r0.x);
    r0.xyz = vec3((f16vec3(r0.xxx) * f16vec3(_in_l5.xyz)));
    r0.w = float(dot(f16vec4(_in_l4.xyzw), f16vec4(_in_l4.xyzw)));
    r0.w = ps_rsq(r0.w);
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(_in_l4.xyz)));
    r2.xyz = vec3((f16vec3(r0.yzx) * f16vec3(r1.zxy)));
    r2.xyz = vec3((f16vec3(r1.yzx) * f16vec3(r0.zxy) + (-(f16vec3(r2.xyz)))));
    r2.xyz = vec3((f16vec3(r2.xyz) * f16vec3(_in_l5.www)));
    r3.xyz = (_def_c33.xxy * _in_l6.xyx);
    r3.w = ps_c[25].x;
    r4 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r3.xy, r3.w));
    r3 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy, r3.w)));
    r4.xy = (r4.xy + f16vec2(_def_c33.ww));
    r4.xy = (r4.xy + r4.xy);
    r2.xyz = vec3((f16vec3(r2.xyz) * r4.yyy));
    r0.xyz = vec3((r4.xxx * f16vec3(r0.xyz) + f16vec3(r2.xyz)));
    r0.w = float((dot(r4.xy, (-(r4.xy))) + float16_t(_def_c33.x)));
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r0.xyz = vec3((f16vec3(r0.www) * f16vec3(r1.xyz) + f16vec3(r0.xyz)));
    r1.xyz = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[21].xyz)));
    r0.xyw = vec3((f16vec3(ps_c[20].xyz) * f16vec3(r0.xxx) + f16vec3(r1.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[22].xyz) * f16vec3(r0.zzz) + f16vec3(r0.xyw)));
    r1.xyz = vec3(ps_nrm16(f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(ps_c[24].xyz) + (-(f16vec3(_in_l3.xyz)))));
    r2.xyz = vec3(ps_nrm16(f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r2.xyz) * f16vec3(_def_c34.xxx)));
    r2.x = float(float16_t(_def_c34.x));
    r2.z = float((float16_t(r2.z) * float16_t(r2.x) + float16_t(ps_c[6].x)));
    r4.x = dot(f16vec3(r0.xyz), f16vec3(ps_c[17].xyz));
    r4.y = dot(f16vec3(r0.xyz), f16vec3(ps_c[18].xyz));
    r4.z = dot(f16vec3(r0.xyz), f16vec3(ps_c[19].xyz));
    r0.z = float(dot(r4.xyz, r4.xyz));
    r0.z = ps_rsq(r0.z);
    r5.xyz = vec3((r4.xyz * f16vec3(r0.zzz) + f16vec3(ps_c[0].xyz)));
    r4.xyz = (r4.xyz * f16vec3(r0.zzz));
    r5.xyz = vec3((f16vec3(r5.xyz) + f16vec3(ps_c[4].xyz)));
    r6.xyz = ps_nrm16(f16vec3(r5.xyz));
    r0.z = float(clamp(dot(r6.xyz, f16vec3(r1.xyz)), float16_t(0.0), float16_t(1.0)));
    r1.w = ps_pow(r0.z, ps_c[5].x);
    r5.xyz = vec3(ps_nrm16(r4.xyz));
    r0.z = float(clamp(dot(f16vec3(r5.xyz), f16vec3(r1.xyz)), float16_t(0.0), float16_t(1.0)));
    r2.w = ps_pow(r0.z, ps_c[5].x);
    r0.z = float((float16_t(r2.w) * float16_t(ps_c[27].x) + float16_t(r1.w)));
    r4.xyz = (f16vec3(r0.zzz) * f16vec3(ps_c[31].xyz));
    r4.xyz = (r4.xyz * f16vec3(ps_c[28].yyy));
    r5 = (_in_l6.xyxx * _def_c33.xxyy + _def_c33.yyyz);
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r5.xy, r5.w)));
    r4.xyz = (r4.xyz * f16vec3(r5.yyy));
    r4.xyz = (r4.xyz * f16vec3(ps_c[31].xyz));
    r0.z = float(dot(f16vec3(r1.xyz), f16vec3(ps_c[0].xyz)));
    r0.z = float((float16_t(r0.z) + float16_t(_def_c34.y)));
    r1.w = float((float16_t(r0.z) * float16_t(_def_c34.z)));
    r0.z = float(clamp((float16_t(r0.z) * float16_t(_def_c34.z) + float16_t(_def_c34.w)), float16_t(0.0), float16_t(1.0)));
    r2.w = float(max(float16_t(r1.w), float16_t(_def_c33.y)));
    r0.z = float((float16_t(r0.z) * float16_t(_def_c35.x) + float16_t(_def_c35.y)));
    r6.xyz = (f16vec3(r0.zzz) * f16vec3(ps_c[32].xyz));
    r7.xyz = (f16vec3(ps_c[31].xyz) * f16vec3(r2.www) + r6.xyz);
    r6.xyz = (r6.xyz * f16vec3(_def_c35.zzz) + r7.xyz);
    r7 = (f16vec4(r3.xyzw) * f16vec4(_in_l8.xyzw));
    r7.xyz = (f16vec3(r5.www) * r7.xyz);
    oC0.w = float(r7.w);
    r6.xyz = (r6.xyz * r7.xyz);
    r6.xyz = (r6.xyz * f16vec3(ps_c[29].yyy));
    r3.xyz = vec3((f16vec3(r3.xyz) * f16vec3(_in_l8.xyz) + (-(r6.xyz))));
    r7.x = (float16_t(ps_c[1].x) * float16_t(r3.x) + r6.x);
    r7.y = (float16_t(ps_c[2].x) * float16_t(r3.y) + r6.y);
    r7.z = (float16_t(ps_c[3].x) * float16_t(r3.z) + r6.z);
    r3.xyz = vec3(((-(r7.xyz)) + f16vec3(_def_c33.xxx)));
    r3.xyz = vec3((r4.xyz * f16vec3(r3.xyz)));
    r3.xyz = vec3((f16vec3(r5.www) * f16vec3(r3.xyz)));
    r3.xyz = vec3((f16vec3(r3.xyz) * f16vec3(_def_c35.www) + r7.xyz));
    r4.xyz = ((-(f16vec3(r3.xyz))) + f16vec3(_def_c33.xxx));
    r6.xyz = ps_nrm16(f16vec3(_in_l7.xyz));
    r0.z = float(clamp(dot(f16vec3(ps_c[12].xyz), r6.xyz), float16_t(0.0), float16_t(1.0)));
    r1.w = ps_pow(r0.z, ps_c[27].y);
    r6.xyz = (f16vec3(r1.www) * f16vec3(ps_c[16].xyz));
    r5.xyz = vec3((f16vec3(r5.yyy) * r6.xyz));
    r5.xyz = vec3((f16vec3(r5.www) * f16vec3(r5.xyz)));
    r5.xyz = vec3((f16vec3(r5.xyz) * f16vec3(ps_c[26].xyz)));
    r4.xyz = (r4.xyz * f16vec3(r5.xyz));
    r4.xyz = (r4.xyz * f16vec3(ps_c[29].xxx));
    r3.xyz = vec3((r4.xyz * f16vec3(_def_c35.www) + f16vec3(r3.xyz)));
    r0.w = float(float16_t(_def_c33.z));
    r2.xy = vec2(f16vec2(ps_c[7].xy));
    r0.xyz = vec3((f16vec3(r0.xyw) + f16vec3(r2.xyz)));
    r2.x = float(dot(f16vec3(r0.xyz), f16vec3(ps_c[17].xyz)));
    r2.y = float(dot(f16vec3(r0.xyz), f16vec3(ps_c[18].xyz)));
    r2.z = float(dot(f16vec3(r0.xyz), f16vec3(ps_c[19].xyz)));
    r0.xyz = vec3(ps_nrm16(f16vec3(r2.xyz)));
    r0.x = float(dot(f16vec3(r0.xyz), f16vec3(r1.xyz)));
    r0.x = float((abs(float16_t(r0.x)) * float16_t(_def_c33.w) + (-(float16_t(_def_c33.z)))));
    r1.x = ps_pow(r0.x, ps_c[28].x);
    r0.xyz = vec3((f16vec3(r1.xxx) * f16vec3(ps_c[8].xyz)));
    r0.xyz = vec3((f16vec3(r5.www) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(ps_c[31].xyz) + f16vec3(r3.xyz)));
    r0.w = float((float16_t(_def_c33.x) + (-(float16_t(_in_l6.z)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[30].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l6.zzz) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[23].xxx)));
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
