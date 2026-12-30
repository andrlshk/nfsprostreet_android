#version 450
// PS_b437771d9e76  profile=ps_3_0  mode=fp32  bindless=1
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
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c6 = vec4(1.0, 0.0, 1.20000005, 1.5);
const vec4 _def_c7 = vec4(0.600000024, 0.300000012, 0.400000006, 2.5999999);
const vec4 _def_c8 = vec4(1.32192802, 0.0, 0.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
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
    vec4 oC0 = vec4(0.0);
    r0.xy = (_def_c6.zw * _in_l3.zw);
    r0.x = clamp(r0.x, float(0.0), float(1.0));
    r1.x = ps_pow(r0.y, _def_c8.x);
    r0.x = (r0.x * _def_c7.x + _def_c7.y);
    r0.x = (r0.x * ps_c[0].x);
    r2.xyz = ps_c[5].xyz;
    r0.xyz = (r2.xyz * r0.xxx + ps_c[1].xyz);
    r2.xyz = (_def_c6.xxy * _in_l3.xyx);
    r2.w = ps_c[3].x;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy, r2.w);
    r0.xyz = (r0.xyz * r2.xyz);
    oC0.w = r2.w;
    r0.xyz = (r0.xyz * _def_c7.zzz);
    r1.yzw = (r0.xyz * r0.xyz);
    r0.xyz = (r0.xyz * (-(r1.yzw)) + r0.xyz);
    r0.xyz = (r0.xyz * _def_c7.www);
    r0.xyz = (r1.xxx * r0.xyz);
    r0.w = (_def_c6.x + (-(_in_l4.x)));
    r1.xyz = (r0.www * ps_c[4].xyz);
    r0.xyz = (r0.xyz * _in_l4.xxx + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[2].xxx);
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
