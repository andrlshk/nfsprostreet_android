#version 450
// PS_d04109e21e7b  profile=ps_3_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[7]; };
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

const vec4 _def_c7 = vec4(1.0, 0.0, 14.0, -0.5);
const vec4 _def_c8 = vec4(7.0, 0.100000001, 0.200000003, 0.833333313);
const vec4 _def_c9 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c10 = vec4(1.5, 0.0, 0.0, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.x = dot(_in_l6.xyzw, _in_l6.xyzw);
    r0.x = ps_rsq(r0.x);
    r0.xyz = (r0.xxx * _in_l6.xyz);
    r1.xyz = (r0.yzx * _in_l5.zxy);
    r1.xyz = (_in_l5.yzx * r0.zxy + (-(r1.xyz)));
    r1.xyz = (r1.xyz * _in_l6.www);
    r0.w = ps_pow(abs(_in_l5.z), _def_c7.z);
    r0.w = ((-(r0.w)) + _def_c7.x);
    r2.xy = _in_l4.xy;
    r3.xyz = (_def_c7.xxy * _in_l3.zwx);
    r3.w = ps_c[2].x;
    r2.zw = r3.zw;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r3.xy, r3.w);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xy, r2.w);
    r1.w = dot(r2.xyz, r2.xyz);
    r1.w = ps_rsq(r1.w);
    r2.zw = (r2.xy * (-(r1.ww)) + r4.xy);
    r2.xy = (r2.xy * r1.ww);
    r2.xy = (r0.ww * r2.zw + r2.xy);
    r2.xy = (r2.xy + _def_c7.ww);
    r2.xy = (r2.xy + r2.xy);
    r1.xyz = (r1.xyz * r2.yyy);
    r0.xyz = (r2.xxx * r0.xyz + r1.xyz);
    r0.w = (dot(r2.xy, (-(r2.xy))) + _def_c7.x);
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r0.xyz = (r0.www * _in_l5.xyz + r0.xyz);
    vec3 _nrm_s_28 = r0.xyz;
    vec4 _nrm_v_28 = r0.xyzw * ps_rsq(dot(_nrm_s_28, _nrm_s_28));
    r1.xyz = _nrm_v_28.xyz;
    r0.x = ps_pow(abs(r1.z), _def_c8.x);
    r0.y = dot(r1.xyz, ps_c[1].xyz);
    r1.xyz = (_def_c7.xxy * _in_l3.xyx);
    r1.w = ps_c[2].x;
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.xy, r1.w);
    r2.xyz = mix(r3.xyz, r1.xyz, r0.xxx);
    r0.xzw = (r2.xyz + _in_l0.xyz);
    r0.xzw = (r0.xzw * _in_l0.www);
    r0.y = (r0.y + _def_c8.z);
    r1.x = (r0.y * _def_c8.w);
    r0.y = clamp((r0.y * _def_c9.x + _def_c9.y), float(0.0), float(1.0));
    r2.x = max(r1.x, _def_c7.y);
    r1.x = clamp(_in_l4.z, float(0.0), float(1.0));
    r2.y = max(_def_c8.y, r1.x);
    r1.x = ((-(r2.y)) + _def_c7.x);
    r1.y = ps_rcp(_in_l7.w);
    r1.z = (_in_l7.z * r1.y + (-(ps_c[6].x)));
    r1.x = (ps_c[6].y * (-(r1.x)) + r1.z);
    r1.zw = ((-(_def_c7.ww)) * _in_l7.xy);
    r1.yz = (r1.zw * r1.yy + (-(_def_c7.ww)));
    r1.w = ((-(r1.z)) + _def_c7.x);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r1.yw);
    r1.x = ((-(r1.x)) + r3.x);
    r1.x = ((r1.x >= float(0.0)) ? (_def_c7.x) : (_def_c7.y));
    r1.x = (r1.x + _in_l5.w);
    r1.x = (r2.x * r1.x);
    r0.y = (r0.y * _def_c9.z + _def_c9.w);
    r1.yzw = (r0.yyy * ps_c[5].xyz);
    r2.xyz = (ps_c[4].xyz * r1.xxx + r1.yzw);
    r1.xyz = (r1.yzw * _def_c10.xxx + r2.xyz);
    r0.xyz = (r0.xzw * r1.xyz);
    r0.w = (_def_c7.x + (-(_in_l4.w)));
    r1.xyz = (r0.www * ps_c[3].xyz);
    r0.xyz = (r0.xyz * _in_l4.www + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[0].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = (r0.xyz * r2.xyz);
    oC0.w = _def_c7.x;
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
