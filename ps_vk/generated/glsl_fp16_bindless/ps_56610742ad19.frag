#version 450
// PS_56610742ad19  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[14]; };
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

const vec4 _def_c14 = vec4(1.0, 0.0, -0.75, -0.5);
const vec4 _def_c15 = vec4(0.100000001, -1.0, 0.0, 1.0);
const vec4 _def_c16 = vec4(0.0, 1.0, -1.0, 0.5);
const vec4 _def_c17 = vec4(0.111111112, 10.0, 0.200000003, 0.833333313);
const vec4 _def_c18 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c19 = vec4(1.5, 0.0, 0.0, 0.0);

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
    vec4 r7 = vec4(0.0);
    vec4 r8 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xyz = (_def_c14.xxy * _in_l3.xyx);
    r0.w = ps_c[7].x;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy, r0.w)));
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r0.xy, r0.w);
    oC0.w = float((float16_t(r1.w) * float16_t(_in_l0.y)));
    r0.xyz = (r0.xyz + _def_c14.www);
    r0.xyz = (r0.xyz + r0.xyz);
    vec3 _nrm_s_7 = _in_l6.xyz;
    vec4 _nrm_v_7 = _in_l6.xyzw * ps_rsq(dot(_nrm_s_7, _nrm_s_7));
    r2.xyz = _nrm_v_7.xyz;
    vec3 _nrm_s_8 = _in_l4.xyz;
    vec4 _nrm_v_8 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_8, _nrm_s_8));
    r3.xyz = _nrm_v_8.xyz;
    r4.xyz = (r2.yzx * r3.zxy);
    r4.xyz = (r3.yzx * r2.zxy + (-(r4.xyz)));
    r4.xyz = (r4.xyz * _in_l6.www);
    r4.xyz = (r0.yyy * r4.xyz);
    r0.xyw = (r0.xxx * r2.xyz + r4.xyz);
    r0.xyz = (r0.zzz * r3.xyz + r0.xyw);
    r2.xyz = (r0.yyy * ps_c[1].xyz);
    r0.xyw = (ps_c[0].xyz * r0.xxx + r2.xyz);
    r0.xyz = (ps_c[2].xyz * r0.zzz + r0.xyw);
    vec3 _nrm_s_18 = r0.xyz;
    vec4 _nrm_v_18 = r0.xyzw * ps_rsq(dot(_nrm_s_18, _nrm_s_18));
    r2.xyz = _nrm_v_18.xyz;
    r0.x = float(dot(f16vec3(_in_l5.xyz), f16vec3(_in_l5.xyz)));
    r0.x = ps_rsq(r0.x);
    r0.xyz = vec3((f16vec3(_in_l5.xyz) * f16vec3(r0.xxx) + f16vec3(ps_c[3].xyz)));
    r3.xyz = vec3(ps_nrm16(f16vec3(r0.xyz)));
    r0.x = float(clamp(dot(f16vec3(r3.xyz), f16vec3(r2.xyz)), float16_t(0.0), float16_t(1.0)));
    r0.y = dot(r2.xyz, ps_c[3].xyz);
    r1.w = ps_pow(r0.x, ps_c[10].x);
    r2 = (_in_l3.xyxx * _def_c14.xxyy + _def_c14.yyyz);
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w)));
    r0.xzw = vec3((f16vec3(r2.xyz) * f16vec3(ps_c[4].xyz)));
    r0.xzw = vec3((f16vec3(r1.www) * f16vec3(r0.xzw)));
    r1.w = clamp(r0.y, float(0.0), float(1.0));
    r0.y = float((float16_t(r0.y) + float16_t(_def_c17.z)));
    r2.x = max(_def_c15.x, r1.w);
    r1.w = ((-(r2.x)) + _def_c14.x);
    r2.x = float((float16_t(r2.x) + (-(float16_t(_def_c15.x)))));
    r2.y = ps_rcp(_in_l7.w);
    r2.z = (_in_l7.z * r2.y + (-(ps_c[13].x)));
    r1.w = (ps_c[13].y * (-(r1.w)) + r2.z);
    r2.w = ps_c[12].w;
    r3 = (r2.wwww * _def_c16.xyxz + _def_c16.wxwx);
    r4.xy = ((-(_def_c14.ww)) * _in_l7.xy);
    r5.x = (r2.y * r4.x);
    r5.y = (r4.y * (-(r2.y)) + (-(_def_c14.w)));
    r3 = (r3.xyzw + r5.xyxy);
    r4.zw = (r5.xy + abs(_def_c14.wy));
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r3.xy);
    r6.z = r6.x;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r3.zw);
    r6.w = r3.x;
    r3 = (r2.wwww * _def_c15.yzwz + _def_c15.zwzw);
    r7.xy = (r4.xy * r2.yy + (-(_def_c14.ww)));
    r5.z = (r4.x * r2.y + (-(_def_c14.w)));
    r7.w = (-(r7.y));
    r2.yz = (r3.xy + r7.xw);
    r3.xy = (r3.zw + r7.xw);
    r8 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.yz);
    r6.x = r8.x;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r3.xy);
    r6.y = r3.x;
    r3 = ((-(r1.wwww)) + r6.xyzw);
    r3 = mix(_def_c14.yyyy, _def_c14.xxxx, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r2.y = dot(r3.xyzw, r3.xyzw);
    r7.z = ((-(r7.y)) + _def_c14.x);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r7.xz);
    r2.z = ((-(r1.w)) + r3.x);
    r2.z = ((r2.z >= float(0.0)) ? (_def_c14.x) : (_def_c14.y));
    r2.y = (r2.y + r2.z);
    r2.zw = (r5.zy + ps_c[5].xx);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.zw);
    r2.zw = (r4.zw + (-(ps_c[5].xx)));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r4.zw);
    r3.yz = r4.xx;
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.zw);
    r3.w = r4.x;
    r3 = ((-(r1.wwww)) + r3.xyzw);
    r3 = mix(_def_c14.yyyy, _def_c14.xxxx, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r1.w = dot(r3.xyzw, r3.xyzw);
    r1.w = (r2.y + r1.w);
    r1.w = float((float16_t(r1.w) * float16_t(_def_c17.x) + float16_t(_in_l5.w)));
    r2.x = float(clamp((float16_t(r2.x) * float16_t(_def_c17.y)), float16_t(0.0), float16_t(1.0)));
    r1.w = float(clamp((float16_t(r1.w) * float16_t(r2.x)), float16_t(0.0), float16_t(1.0)));
    r2.x = float((float16_t(r0.y) * float16_t(_def_c17.w)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(_def_c18.x) + float16_t(_def_c18.y)), float16_t(0.0), float16_t(1.0)));
    r3.x = float(max(float16_t(r2.x), float16_t(_def_c14.y)));
    r2.x = float((float16_t(r1.w) * float16_t(r3.x)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c18.z) + float16_t(_def_c18.w)));
    r2.yzw = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[9].xyz)));
    r3.xyz = vec3((f16vec3(ps_c[8].xyz) * f16vec3(r2.xxx) + f16vec3(r2.yzw)));
    r2.xyz = vec3((f16vec3(r2.yzw) * f16vec3(_def_c19.xxx) + f16vec3(r3.xyz)));
    r3 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), _in_l3.zw)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(r3.xxx)));
    r3.yzw = vec3((f16vec3(r1.xyz) * (-(f16vec3(r2.xyz))) + f16vec3(_def_c14.xxx)));
    r1.xyz = vec3((f16vec3(r2.xyz) * f16vec3(r1.xyz)));
    r0.xyz = vec3((f16vec3(r0.xzw) * f16vec3(r3.yzw)));
    r0.xyz = vec3((f16vec3(r1.www) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r3.xxx) + f16vec3(r1.xyz)));
    r0.w = float((float16_t(_def_c14.x) + (-(float16_t(_in_l0.z)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[11].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l0.zzz) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[6].xxx)));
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
