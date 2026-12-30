#version 450
// PS_236b5059a38f  profile=ps_2_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[9]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c9 = vec4(2.20000005, 1.5, 0.100000001, 10.0);
const vec4 _def_c10 = vec4(0.212500006, 0.715399981, 0.0720999986, 0.588235319);
const vec4 _def_c11 = vec4(0.300000012, 0.699999988, 1.0, 0.0);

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
float ps_log(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? -3.4028234e38 : log2(ax);
#else
    return log2(ax);
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy);
    r2.x = ps_log(r0.x);
    r2.y = ps_log(r0.y);
    r2.z = ps_log(r0.z);
    r0.xyz = (r2.xyz * _def_c9.xxx);
    r2.x = exp2(r0.x);
    r2.y = exp2(r0.y);
    r2.z = exp2(r0.z);
    r0.xyz = (r2.xyz * ps_c[4].xyz);
    vec3 _nrm_s_10 = _in_l6.xyz;
    vec4 _nrm_v_10 = _in_l6.xyzw * ps_rsq(dot(_nrm_s_10, _nrm_s_10));
    r2.xyz = _nrm_v_10.xyz;
    r0.w = clamp(dot(ps_c[0].xyz, r2.xyz), float(0.0), float(1.0));
    r2.w = ps_pow(r0.w, _def_c9.y);
    r0.w = clamp(dot(ps_c[1].xyz, r2.xyz), float(0.0), float(1.0));
    r1.x = clamp(dot(ps_c[2].xyz, r2.xyz), float(0.0), float(1.0));
    r0.w = (r0.w * r0.w);
    r0.w = (r1.z * r0.w + r2.w);
    r0.w = (r1.x + r0.w);
    r1.x = (r0.w * _def_c9.z);
    r1.x = dot(_def_c10.xyz, r1.xxx);
    r0.w = (r0.w * _def_c9.z + (-(r1.x)));
    r0.w = (ps_c[8].x * r0.w + r1.x);
    r1.xyz = (r0.www * _in_l5.xyz);
    r1.xyz = (r0.xyz * r1.xyz);
    r1.xyz = (r1.xyz * _def_c9.www);
    vec3 _nrm_s_25 = _in_l4.xyz;
    vec4 _nrm_v_25 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_25, _nrm_s_25));
    r2.xyz = _nrm_v_25.xyz;
    r0.w = clamp(dot(ps_c[0].xyz, r2.xyz), float(0.0), float(1.0));
    r2.x = clamp(dot(ps_c[3].xyz, r2.xyz), float(0.0), float(1.0));
    r2.y = ps_pow(r0.w, ps_c[7].y);
    r2.yzw = (r2.yyy * ps_c[5].zyx);
    r2.yzw = (r1.www * r2.yzw);
    r0.w = (r1.w * _def_c11.x + _def_c11.y);
    r1.xyz = (r1.xyz * r0.www + r2.wzy);
    r0.w = ps_pow(r2.x, ps_c[7].y);
    r2.xyz = (r0.www * ps_c[6].xyz);
    r1.xyz = (r2.xyz * r1.www + r1.xyz);
    r0.xyz = (r0.xyz * ps_c[7].zzz + r1.xyz);
    r1.x = ps_log(r0.x);
    r1.y = ps_log(r0.y);
    r1.z = ps_log(r0.z);
    r0.xyz = (r1.xyz * _def_c10.www);
    r1.x = exp2(r0.x);
    r1.y = exp2(r0.y);
    r1.z = exp2(r0.z);
    r1.w = _def_c11.z;
    oC0 = r1.xyzw;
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
