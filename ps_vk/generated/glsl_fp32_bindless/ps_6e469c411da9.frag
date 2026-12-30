#version 450
// PS_6e469c411da9  profile=ps_3_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[10]; };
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

const vec4 _def_c10 = vec4(1.0, 0.0, -1.0, -3.0);
const vec4 _def_c11 = vec4(1.0, 0.0, -4.0, 0.100000001);
const vec4 _def_c12 = vec4(0.111111112, 10.0, 0.699999988, 0.200000003);
const vec4 _def_c13 = vec4(0.300000012, 0.589999974, 0.109999999, 0.699999988);
const vec4 _def_c14 = vec4(0.800000012, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c15 = vec4(1.5, -0.959999979, 1.0, 0.0500000007);
const vec4 _def_c16 = vec4(0.5, 0.0, 1.0, -1.0);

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

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 r6 = vec4(0.0);
    vec4 r7 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = (_in_l3.xyxx * _def_c10.xxyy + _def_c10.yyyz);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy, r0.w);
    oC0.w = (r0.w * _in_l0.y);
    r1.xyz = (r0.xyz * _def_c12.zzz);
    r2 = (_in_l3.zwxz * _def_c10.xxyy + _def_c10.yyyw);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r2.xy, r2.w);
    r0.xyz = (r0.xyz * (-(_def_c12.zzz)) + r2.xyz);
    r0.xyz = (r2.www * r0.xyz + r1.xyz);
    r1.xyz = ((-(r0.xyz)) + _def_c10.xxx);
    r2 = (_in_l4.xyxx * _def_c11.xxyy + _def_c11.yyyz);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w);
    r3.xyz = ((-(r2.xyz)) + _def_c10.xxx);
    r3.xyz = (r3.xyz + r3.xyz);
    r1.xyz = (r3.xyz * (-(r1.xyz)) + _def_c10.xxx);
    r3.xyz = (r0.xyz * r2.xyz);
    r3.xyz = (r3.xyz + r3.xyz);
    r1.w = dot(r2.xyz, _def_c13.xyz);
    r1.w = (r1.w + (-(_def_c16.x)));
    r1.xyz = mix(r3.xyz, r1.xyz, vec3(greaterThanEqual(r1.www, vec3(0.0))));
    r3.xyz = mix(r0.xyz, r1.xyz, r2.www);
    r0.xyz = (r3.xyz * _in_l0.xxx);
    r1.x = clamp(_in_l5.w, float(0.0), float(1.0));
    r2.x = max(_def_c11.w, r1.x);
    r1.x = ((-(r2.x)) + _def_c10.x);
    r1.y = (r2.x + (-(_def_c11.w)));
    r1.z = ps_rcp(_in_l7.w);
    r1.w = (_in_l7.z * r1.z + (-(ps_c[8].x)));
    r1.x = (ps_c[8].y * (-(r1.x)) + r1.w);
    r2 = _def_c16.xyzw;
    r2 = (ps_c[7].wwww * r2.yzyw + r2.xyxy);
    r3.xy = (_def_c16.xx * _in_l7.xy);
    r4.x = (r1.z * r3.x);
    r4.y = (r3.y * (-(r1.z)) + _def_c16.x);
    r2 = (r2.xyzw + r4.xyxy);
    r3.zw = (r4.xy + _def_c16.xy);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy);
    r5.z = r5.x;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.zw);
    r5.w = r2.x;
    r2.xyz = _def_c10.xyz;
    r2 = (ps_c[7].wwww * r2.zyxy + r2.yxyx);
    r6.xy = (r3.xy * r1.zz + _def_c16.xx);
    r4.z = (r3.x * r1.z + _def_c16.x);
    r6.w = (-(r6.y));
    r1.zw = (r2.xy + r6.xw);
    r2.xy = (r2.zw + r6.xw);
    r7 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.zw);
    r5.x = r7.x;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy);
    r5.y = r2.x;
    r2 = ((-(r1.xxxx)) + r5.xyzw);
    r2 = mix(_def_c10.yyyy, _def_c10.xxxx, vec4(greaterThanEqual(r2.xyzw, vec4(0.0))));
    r1.z = dot(r2.xyzw, r2.xyzw);
    r6.z = ((-(r6.y)) + _def_c10.x);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r6.xz);
    r1.w = ((-(r1.x)) + r2.x);
    r1.w = ((r1.w >= float(0.0)) ? (_def_c10.x) : (_def_c10.y));
    r1.z = (r1.z + r1.w);
    r2.xy = (r4.zy + ps_c[9].xx);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy);
    r3.xy = (r3.zw + (-(ps_c[9].xx)));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.zw);
    r2.yz = r4.xx;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r3.xy);
    r2.w = r3.x;
    r2 = ((-(r1.xxxx)) + r2.xyzw);
    r2 = mix(_def_c10.yyyy, _def_c10.xxxx, vec4(greaterThanEqual(r2.xyzw, vec4(0.0))));
    r1.x = dot(r2.xyzw, r2.xyzw);
    r1.x = (r1.z + r1.x);
    r1.x = (r1.x * _def_c12.x + _in_l4.z);
    r1.y = clamp((r1.y * _def_c12.y), float(0.0), float(1.0));
    r1.x = clamp((r1.x * r1.y), float(0.0), float(1.0));
    r1.y = (r1.x * _def_c14.x + _def_c14.y);
    r0.w = (r0.w * r1.x);
    r1.x = (_def_c12.w + _in_l5.w);
    r1.z = (r1.x * _def_c14.z);
    r1.x = clamp((r1.x * _def_c14.z + _def_c14.w), float(0.0), float(1.0));
    r2.x = max(r1.z, _def_c10.y);
    r1.y = (r1.y * r2.x);
    r1.x = (r1.x * _def_c13.x + _def_c13.w);
    r1.xzw = (r1.xxx * ps_c[4].xyz);
    r2.xyz = (ps_c[3].xyz * r1.yyy + r1.xzw);
    r1.xyz = (r1.xzw * _def_c15.xxx + r2.xyz);
    r1.w = dot(_in_l6.xyz, _in_l6.xyz);
    r1.w = ps_rsq(r1.w);
    r2.xyz = (_in_l6.xyz * r1.www + ps_c[1].xyz);
    vec3 _nrm_s_86 = r2.xyz;
    vec4 _nrm_v_86 = r2.xyzw * ps_rsq(dot(_nrm_s_86, _nrm_s_86));
    r3.xyz = _nrm_v_86.xyz;
    r1.w = clamp(dot(r3.xyz, _in_l5.xyz), float(0.0), float(1.0));
    r2.x = ps_pow(r1.w, ps_c[6].y);
    r2.x = (r2.x * _def_c15.y + _def_c15.z);
    r2.x = ps_rcp(r2.x);
    r2.x = (r2.x * _def_c15.w);
    r2.x = (r2.x * r2.x);
    r1.w = (r1.w * r2.x);
    r2.xyz = (r1.www * ps_c[5].xyz);
    r2.xyz = (r2.xyz * ps_c[5].www);
    r2.xyz = (r0.www * r2.xyz);
    r0.xyz = (r0.xyz * r1.xyz + r2.xyz);
    r0.w = (_def_c10.x + (-(_in_l0.z)));
    r1.xyz = (r0.www * ps_c[2].xyz);
    r0.xyz = (r0.xyz * _in_l0.zzz + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[0].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = (r0.xyz * r2.xyz);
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
