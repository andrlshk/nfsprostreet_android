#version 450
// PS_e65d44c4a029  profile=ps_2_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[6]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c6 = vec4(0.0, 14.0, 1.0, -0.5);
const vec4 _def_c7 = vec4(7.0, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c8 = vec4(0.300000012, 0.699999988, 1.5, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.w = dot(_in_l6.xyzw, _in_l6.xyzw);
    r0.x = ps_rsq(r0.w);
    r0.xyz = (r0.xxx * _in_l6.xyz);
    r1.xyz = (r0.yzx * _in_l5.zxy);
    r1.xyz = (_in_l5.yzx * r0.zxy + (-(r1.xyz)));
    r1.xyz = (r1.xyz * _in_l6.www);
    r0.w = abs(_in_l5.z);
    r1.w = ps_pow(r0.w, _def_c6.y);
    r0.w = ((-(r1.w)) + _def_c6.z);
    r2.xy = _in_l4.xy;
    r3.z = _def_c6.x;
    r3.w = ps_c[2].x;
    r4.zw = r3.zw;
    r2.zw = r4.zw;
    r3.xy = _in_l3.xy;
    r4.x = _in_l3.z;
    r4.y = _in_l3.w;
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy, r2.w);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy, r3.w);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r4.xy, r4.w);
    r1.w = dot(r2.xyz, r2.xyz);
    r1.w = ps_rsq(r1.w);
    r2.zw = (r2.yx * (-(r1.ww)) + r5.yx);
    r2.xy = (r2.xy * r1.ww);
    r2.xy = (r0.ww * r2.wz + r2.xy);
    r2.xy = (r2.xy + _def_c6.ww);
    r2.xy = (r2.xy + r2.xy);
    r1.xyz = (r1.xyz * r2.yyy);
    r0.xyz = (r2.xxx * r0.xyz + r1.xyz);
    r0.w = (dot(r2.xy, (-(r2.xy))) + _def_c6.z);
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r0.xyz = (r0.www * _in_l5.xyz + r0.xyz);
    vec3 _nrm_s_34 = r0.xyz;
    vec4 _nrm_v_34 = r0.xyzw * ps_rsq(dot(_nrm_s_34, _nrm_s_34));
    r1.xyz = _nrm_v_34.xyz;
    r1.w = abs(r1.z);
    r3.w = dot(r1.xyz, ps_c[1].xyz);
    r4.w = ps_pow(r1.w, _def_c7.x);
    r0.xyz = mix(r4.xyz, r3.xyz, r4.www);
    r0.xyz = (r0.xyz + _in_l0.xyz);
    r0.xyz = (r0.xyz * _in_l0.www);
    r0.w = (r3.w + _def_c7.y);
    r1.x = (r0.w * _def_c7.z);
    r0.w = clamp((r0.w * _def_c7.z + _def_c7.w), float(0.0), float(1.0));
    r2.x = max(r1.x, _def_c6.x);
    r0.w = (r0.w * _def_c8.x + _def_c8.y);
    r1.xyz = (r0.www * ps_c[5].xyz);
    r2.xyz = (ps_c[4].xyz * r2.xxx + r1.xyz);
    r1.xyz = (r1.xyz * _def_c8.zzz + r2.xyz);
    r0.xyz = (r0.xyz * r1.xyz);
    r0.w = ((-(_in_l4.w)) + _def_c6.z);
    r1.xyz = (r0.www * ps_c[3].xyz);
    r0.xyz = (r0.xyz * _in_l4.www + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[0].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    r0.xyz = (r0.xyz * r2.xyz);
    r0.w = _def_c6.z;
    oC0 = r0.xyzw;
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
