#version 450
// PS_ef8d00f2d8d2  profile=ps_2_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[11]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c11 = vec4(0.0, -0.75, -0.5, 0.200000003);
const vec4 _def_c12 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c13 = vec4(1.5, 0.0, 0.0, 0.0);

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
    r0.w = dot(_in_l5.xyz, _in_l5.xyz);
    r0.x = ps_rsq(r0.w);
    r0.xyz = (_in_l5.xyz * r0.xxx + ps_c[3].xyz);
    vec3 _nrm_s_3 = r0.xyz;
    vec4 _nrm_v_3 = r0.xyzw * ps_rsq(dot(_nrm_s_3, _nrm_s_3));
    r1.xyz = _nrm_v_3.xyz;
    vec3 _nrm_s_4 = _in_l6.xyz;
    vec4 _nrm_v_4 = _in_l6.xyzw * ps_rsq(dot(_nrm_s_4, _nrm_s_4));
    r0.xyz = _nrm_v_4.xyz;
    vec3 _nrm_s_5 = _in_l4.xyz;
    vec4 _nrm_v_5 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_5, _nrm_s_5));
    r2.xyz = _nrm_v_5.xyz;
    r3.xyz = (r0.yzx * r2.zxy);
    r3.xyz = (r2.yzx * r0.zxy + (-(r3.xyz)));
    r3.xyz = (r3.xyz * _in_l6.www);
    r4.w = ps_c[6].x;
    r4.xy = _in_l3.xy;
    r4.z = _def_c11.x;
    r5.xyz = r4.xyz;
    r5.w = _def_c11.y;
    r6.x = _in_l3.z;
    r6.y = _in_l3.w;
    r7 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r4.xy, r4.w);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy, r4.w);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r5.xy, r5.w);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r6.xy);
    r6.yzw = (r7.zyx + _def_c11.zzz);
    r6.yzw = (r6.yzw + r6.yzw);
    r3.xyz = (r3.xyz * r6.zzz);
    r0.xyz = (r6.www * r0.xyz + r3.xyz);
    r0.xyz = (r6.yyy * r2.xyz + r0.xyz);
    r2.xyz = (r0.yyy * ps_c[1].xyz);
    r2.xyz = (ps_c[0].xyz * r0.xxx + r2.xyz);
    r0.xyz = (ps_c[2].xyz * r0.zzz + r2.xyz);
    vec3 _nrm_s_28 = r0.xyz;
    vec4 _nrm_v_28 = r0.xyzw * ps_rsq(dot(_nrm_s_28, _nrm_s_28));
    r2.xyz = _nrm_v_28.xyz;
    r2.w = clamp(dot(r1.xyz, r2.xyz), float(0.0), float(1.0));
    r5.w = dot(r2.xyz, ps_c[3].xyz);
    r0.x = ps_pow(r2.w, ps_c[9].x);
    r0.yzw = (r5.zyx * ps_c[4].zyx);
    r0.xyz = (r0.xxx * r0.wzy);
    r0.w = (r5.w + _def_c11.w);
    r1.x = (r0.w * _def_c12.x);
    r0.w = clamp((r0.w * _def_c12.x + _def_c12.y), float(0.0), float(1.0));
    r2.x = max(r1.x, _def_c11.x);
    r0.w = (r0.w * _def_c12.z + _def_c12.w);
    r1.xyz = (r0.www * ps_c[8].xyz);
    r2.xyz = (ps_c[7].xyz * r2.xxx + r1.xyz);
    r1.xyz = (r1.xyz * _def_c13.xxx + r2.xyz);
    r2.xyz = (r4.xyz * r6.xxx);
    r3.w = (r4.w * _in_l0.y);
    r4.xyz = (r2.xyz * (-(r1.xyz)) + _def_c12.yyy);
    r1.xyz = (r1.xyz * r2.xyz);
    r0.xyz = (r0.xyz * r4.xyz);
    r0.xyz = (r0.xyz * r6.xxx + r1.xyz);
    r0.w = ((-(_in_l0.z)) + _def_c12.y);
    r1.xyz = (r0.www * ps_c[10].xyz);
    r0.xyz = (r0.xyz * _in_l0.zzz + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[5].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    r3.xyz = (r0.xyz * r2.xyz);
    oC0 = r3.xyzw;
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
