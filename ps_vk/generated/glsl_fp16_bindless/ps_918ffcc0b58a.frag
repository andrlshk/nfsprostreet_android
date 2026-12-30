#version 450
// PS_918ffcc0b58a  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[13]; };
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

const vec4 _def_c13 = vec4(1.0, 0.0, -0.5, -2.0);
const vec4 _def_c14 = vec4(0.0039138943, -1.0, -2.0, -0.212114394);
const vec4 _def_c15 = vec4(0.636619747, 0.159154937, -1.0, 1.0);
const vec4 _def_c16 = vec4(-0.0187292993, 0.0742610022, -2.0, 3.14159274);
const vec4 _def_c17 = vec4(0.209999993, 0.0, 1.0, 1.57072878);
const vec4 _def_c18 = vec4(0.783999979, 0.280000001, 5.0, -0.100000001);
const vec4 _def_c19 = vec4(-1.0, 0.0, 1.0, 0.5);
const vec4 _def_c20 = vec4(0.111111112, 10.0, 0.699999988, 0.300000012);
const vec4 _def_c21 = vec4(0.200000003, 0.075000003, 0.0850000009, 2.70000005);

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
    r0 = (_in_l3.xyxx * _def_c13.xxyy + _def_c13.yyyz);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy, r0.w);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r0.xy, r0.w);
    r1 = (r1.xyzw * (-(_def_c13.wwww)) + (-(_def_c13.xxxx)));
    r2.x = dot(r1.xyzw, ps_c[0].xyzw);
    r0 = (r0.xyzw * (-(_def_c13.wwww)) + (-(_def_c13.xxxx)));
    r2.y = dot(r0.xyzw, ps_c[1].xyzw);
    r2.x = (r2.x + r2.y);
    r2.x = (r2.x + ps_c[7].x);
    r2.w = dot(r1.xyzw, ps_c[2].xyzw);
    r1.x = dot(r1.xyzw, ps_c[4].xyzw);
    r1.y = dot(r0.xyzw, ps_c[3].xyzw);
    r0.x = dot(r0.xyzw, ps_c[5].xyzw);
    r0.y = (r2.w + r1.y);
    r2.z = (r0.y + ps_c[7].y);
    r0.x = (r1.x + r0.x);
    r2.y = (r0.x + ps_c[7].z);
    r0.xyz = (r2.xyz * _def_c14.xxx + _def_c14.yyz);
    r1.xyz = vec3((f16vec3(r2.xyz) * f16vec3(_def_c14.xxx) + f16vec3(_def_c14.yyy)));
    r0.xyz = (r0.xyz * _def_c17.xxx + _def_c17.yyz);
    vec3 _nrm_s_20 = r0.xyz;
    vec4 _nrm_v_20 = r0.xyzw * ps_rsq(dot(_nrm_s_20, _nrm_s_20));
    r2.xyz = _nrm_v_20.xyz;
    vec3 _nrm_s_21 = _in_l5.xyz;
    vec4 _nrm_v_21 = _in_l5.xyzw * ps_rsq(dot(_nrm_s_21, _nrm_s_21));
    r0.xyz = _nrm_v_21.xyz;
    r0.x = dot(r0.xyz, r2.xyz);
    r0.y = clamp(r0.x, float(0.0), float(1.0));
    r1.w = max((-(_def_c18.w)), r0.y);
    r0.y = ((-(r1.w)) + _def_c13.x);
    r0.z = float((float16_t(r1.w) + float16_t(_def_c18.w)));
    r0.w = ps_rcp(_in_l8.w);
    r1.w = (_in_l8.z * r0.w + (-(ps_c[11].x)));
    r3.xy = (r0.ww * _in_l8.xy);
    r0.y = (ps_c[11].y * (-(r0.y)) + r1.w);
    r4 = _def_c19.xyzw;
    r5 = (ps_c[10].wwww * r4.xyzy + r4.yzyz);
    r6.xy = (r3.xy * (-(_def_c13.zz)) + (-(_def_c13.zz)));
    r6.w = (-(r6.y));
    r3.zw = (r5.xy + r6.xw);
    r5.xy = (r5.zw + r6.xw);
    r7 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.zw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r5.xy);
    r7.y = r5.x;
    r4 = (ps_c[10].wwww * r4.yzyx + r4.wywy);
    r5.x = (r3.x * (-(_def_c13.z)));
    r5.y = (r3.y * _def_c13.z + (-(_def_c13.z)));
    r3.zw = (r4.xy + r5.xy);
    r4.xy = (r4.zw + r5.xy);
    r4.zw = (r5.xy + abs(_def_c13.zy));
    r8 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.zw);
    r7.z = r8.x;
    r8 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r4.xy);
    r7.w = r8.x;
    r7 = ((-(r0.yyyy)) + r7.xyzw);
    r7 = mix(_def_c13.yyyy, _def_c13.xxxx, vec4(greaterThanEqual(r7.xyzw, vec4(0.0))));
    r0.w = dot(r7.xyzw, r7.xyzw);
    r6.z = ((-(r6.y)) + _def_c13.x);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r6.xz);
    r1.w = ((-(r0.y)) + r6.x);
    r1.w = ((r1.w >= float(0.0)) ? (_def_c13.x) : (_def_c13.y));
    r0.w = (r0.w + r1.w);
    r5.z = (r3.x * (-(_def_c13.z)) + (-(_def_c13.z)));
    r3.xy = vec2((f16vec2(r3.xy) * f16vec2(r3.xy)));
    r3.zw = (r5.zy + ps_c[12].xx);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.zw);
    r3.zw = (r4.zw + (-(ps_c[12].xx)));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r4.zw);
    r5.yz = r4.xx;
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.zw);
    r5.w = r4.x;
    r4 = ((-(r0.yyyy)) + r5.xyzw);
    r4 = mix(_def_c13.yyyy, _def_c13.xxxx, vec4(greaterThanEqual(r4.xyzw, vec4(0.0))));
    r0.y = dot(r4.xyzw, r4.xyzw);
    r0.y = (r0.w + r0.y);
    r3.xy = vec2(clamp((f16vec2(r3.xy) * (-(f16vec2(r3.xy))) + f16vec2(_def_c13.xx)), f16vec2(0.0), f16vec2(1.0)));
    r0.w = float((float16_t(r3.x) * (-(float16_t(r3.y))) + float16_t(_def_c13.x)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c20.x) + float16_t(r0.w)));
    r0.z = float(clamp((float16_t(r0.z) * float16_t(_def_c20.y)), float16_t(0.0), float16_t(1.0)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(r0.z)), float16_t(0.0), float16_t(1.0)));
    r0.z = float((float16_t(r0.y) * float16_t(_def_c20.z) + float16_t(_def_c20.w)));
    vec3 _nrm_s_77 = _in_l4.xyz;
    vec4 _nrm_v_77 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_77, _nrm_s_77));
    r3.xyz = _nrm_v_77.xyz;
    r0.w = dot((-(r3.xyz)), r2.xyz);
    r0.w = (r0.w + r0.w);
    r4.xyz = (r2.xyz * (-(r0.www)) + (-(r3.xyz)));
    r0.w = float(dot(f16vec3(r3.xyz), f16vec3(r2.xyz)));
    r1.w = (abs(r4.z) * _def_c16.x + _def_c16.y);
    r1.w = (r1.w * abs(r4.z) + _def_c14.w);
    r1.w = (r1.w * abs(r4.z) + _def_c17.w);
    r2.x = ((-abs(r4.z)) + _def_c13.x);
    r2.x = ps_rsq(r2.x);
    r2.x = ps_rcp(r2.x);
    r1.w = (r1.w * r2.x);
    r2.x = (r1.w * _def_c16.z + _def_c16.w);
    r2.y = ((r4.z >= float(0.0)) ? (_def_c13.y) : (_def_c13.x));
    r1.w = (r2.x * r2.y + r1.w);
    r2.y = (r1.w * _def_c15.x);
    r1.w = (dot(r4.xy, r4.xy) + _def_c13.y);
    r1.w = ps_rsq(r1.w);
    r2.zw = (r4.xy * r1.ww);
    r3.xy = (_def_c15.zw * _in_l6.yx);
    r1.w = (dot(r3.xy, r2.zw) + _def_c13.y);
    r2.z = (dot(_in_l6.xy, r2.zw) + _def_c13.y);
    r2.w = (abs(r2.z) * _def_c16.x + _def_c16.y);
    r2.w = (r2.w * abs(r2.z) + _def_c14.w);
    r2.w = (r2.w * abs(r2.z) + _def_c17.w);
    r3.x = ((-abs(r2.z)) + _def_c13.x);
    r2.z = ((r2.z >= float(0.0)) ? (_def_c13.y) : (_def_c13.x));
    r3.x = ps_rsq(r3.x);
    r3.x = ps_rcp(r3.x);
    r2.w = (r2.w * r3.x);
    r3.x = (r2.w * _def_c16.z + _def_c16.w);
    r2.z = (r3.x * r2.z + r2.w);
    r2.w = (r2.z * _def_c15.y);
    r2.z = (r2.z * (-(_def_c15.y)) + _def_c15.w);
    r2.x = ((r1.w >= float(0.0)) ? (r2.w) : (r2.z));
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy)));
    r1.w = float((float16_t(r2.w) * float16_t(r2.w)));
    r1.w = float((float16_t(r1.w) * float16_t(r1.w)));
    r1.w = float((float16_t(r1.w) * float16_t(_def_c18.x) + float16_t(_def_c18.y)));
    r2.xyz = vec3((f16vec3(r2.xyz) * f16vec3(r1.www)));
    r2.xyz = vec3((f16vec3(r0.zzz) * f16vec3(r2.xyz)));
    r1.w = ps_pow(r0.w, _def_c21.x);
    r0.z = float(((-(float16_t(r1.w))) + float16_t(_def_c13.x)));
    r2.xyz = vec3((f16vec3(r2.xyz) * f16vec3(r0.zzz)));
    r0.z = float((float16_t(r1.y) * float16_t(_def_c21.x)));
    r0.w = float(clamp(dot(f16vec3(_in_l7.xyz), f16vec3(r1.xyz)), float16_t(0.0), float16_t(1.0)));
    r1.xyz = vec3((f16vec3(r0.xxx) * f16vec3(_def_c21.yyz) + f16vec3(r0.zzz)));
    r1.xyz = vec3((f16vec3(r2.xyz) * f16vec3(_def_c21.www) + f16vec3(r1.xyz)));
    r0.x = float((float16_t(r0.w) * float16_t(_def_c18.z)));
    r0.z = float((float16_t(r0.w) * float16_t(_def_c18.z) + float16_t(_def_c18.w)));
    r0.x = float(((float16_t(r0.z) >= float16_t(0.0)) ? ((-(float16_t(_def_c18.w)))) : (float16_t(r0.x))));
    r0.x = float((float16_t(r0.y) * float16_t(r0.x)));
    r0.xyz = vec3((f16vec3(r0.xxx) * f16vec3(ps_c[8].xyz) + f16vec3(r1.xyz)));
    r0.w = ps_rcp(_in_l3.z);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www)));
    r0.w = float((float16_t(_def_c13.x) + (-(float16_t(_in_l3.w)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[9].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[6].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    oC0.w = float(float16_t(_in_l3.z));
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
