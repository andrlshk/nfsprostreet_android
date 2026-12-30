#version 450
// PS_341e8a96cb71  profile=ps_3_0  mode=fp32  bindless=1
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
    r0.x = dot(_in_l5.xyzw, _in_l5.xyzw);
    r0.x = ps_rsq(r0.x);
    r0.xyz = (r0.xxx * _in_l5.xyz);
    r0.w = dot(_in_l4.xyzw, _in_l4.xyzw);
    r0.w = ps_rsq(r0.w);
    r1.xyz = (r0.www * _in_l4.xyz);
    r2.xyz = (r0.yzx * r1.zxy);
    r2.xyz = (r1.yzx * r0.zxy + (-(r2.xyz)));
    r2.xyz = (r2.xyz * _in_l5.www);
    r3.xyz = (_def_c33.xxy * _in_l6.xyx);
    r3.w = ps_c[25].x;
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r3.xy, r3.w);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy, r3.w);
    r4.xy = (r4.xy + _def_c33.ww);
    r4.xy = (r4.xy + r4.xy);
    r2.xyz = (r2.xyz * r4.yyy);
    r0.xyz = (r4.xxx * r0.xyz + r2.xyz);
    r0.w = (dot(r4.xy, (-(r4.xy))) + _def_c33.x);
    r0.w = ps_rsq(r0.w);
    r0.w = ps_rcp(r0.w);
    r0.xyz = (r0.www * r1.xyz + r0.xyz);
    r1.xyz = (r0.yyy * ps_c[21].xyz);
    r0.xyw = (ps_c[20].xyz * r0.xxx + r1.xyz);
    r0.xyz = (ps_c[22].xyz * r0.zzz + r0.xyw);
    vec3 _nrm_s_24 = r0.xyz;
    vec4 _nrm_v_24 = r0.xyzw * ps_rsq(dot(_nrm_s_24, _nrm_s_24));
    r1.xyz = _nrm_v_24.xyz;
    r0.xyz = (ps_c[24].xyz + (-(_in_l3.xyz)));
    vec3 _nrm_s_26 = r0.xyz;
    vec4 _nrm_v_26 = r0.xyzw * ps_rsq(dot(_nrm_s_26, _nrm_s_26));
    r2.xyz = _nrm_v_26.xyz;
    r0.xyz = (r2.xyz * _def_c34.xxx);
    r2.x = _def_c34.x;
    r2.z = (r2.z * r2.x + ps_c[6].x);
    r4.x = dot(r0.xyz, ps_c[17].xyz);
    r4.y = dot(r0.xyz, ps_c[18].xyz);
    r4.z = dot(r0.xyz, ps_c[19].xyz);
    r0.z = dot(r4.xyz, r4.xyz);
    r0.z = ps_rsq(r0.z);
    r5.xyz = (r4.xyz * r0.zzz + ps_c[0].xyz);
    r4.xyz = (r4.xyz * r0.zzz);
    r5.xyz = (r5.xyz + ps_c[4].xyz);
    vec3 _nrm_s_38 = r5.xyz;
    vec4 _nrm_v_38 = r5.xyzw * ps_rsq(dot(_nrm_s_38, _nrm_s_38));
    r6.xyz = _nrm_v_38.xyz;
    r0.z = clamp(dot(r6.xyz, r1.xyz), float(0.0), float(1.0));
    r1.w = ps_pow(r0.z, ps_c[5].x);
    vec3 _nrm_s_41 = r4.xyz;
    vec4 _nrm_v_41 = r4.xyzw * ps_rsq(dot(_nrm_s_41, _nrm_s_41));
    r5.xyz = _nrm_v_41.xyz;
    r0.z = clamp(dot(r5.xyz, r1.xyz), float(0.0), float(1.0));
    r2.w = ps_pow(r0.z, ps_c[5].x);
    r0.z = (r2.w * ps_c[27].x + r1.w);
    r4.xyz = (r0.zzz * ps_c[31].xyz);
    r4.xyz = (r4.xyz * ps_c[28].yyy);
    r5 = (_in_l6.xyxx * _def_c33.xxyy + _def_c33.yyyz);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r5.xy, r5.w);
    r4.xyz = (r4.xyz * r5.yyy);
    r4.xyz = (r4.xyz * ps_c[31].xyz);
    r0.z = dot(r1.xyz, ps_c[0].xyz);
    r0.z = (r0.z + _def_c34.y);
    r1.w = (r0.z * _def_c34.z);
    r0.z = clamp((r0.z * _def_c34.z + _def_c34.w), float(0.0), float(1.0));
    r2.w = max(r1.w, _def_c33.y);
    r0.z = (r0.z * _def_c35.x + _def_c35.y);
    r6.xyz = (r0.zzz * ps_c[32].xyz);
    r7.xyz = (ps_c[31].xyz * r2.www + r6.xyz);
    r6.xyz = (r6.xyz * _def_c35.zzz + r7.xyz);
    r7 = (r3.xyzw * _in_l8.xyzw);
    r7.xyz = (r5.www * r7.xyz);
    oC0.w = r7.w;
    r6.xyz = (r6.xyz * r7.xyz);
    r6.xyz = (r6.xyz * ps_c[29].yyy);
    r3.xyz = (r3.xyz * _in_l8.xyz + (-(r6.xyz)));
    r7.x = (ps_c[1].x * r3.x + r6.x);
    r7.y = (ps_c[2].x * r3.y + r6.y);
    r7.z = (ps_c[3].x * r3.z + r6.z);
    r3.xyz = ((-(r7.xyz)) + _def_c33.xxx);
    r3.xyz = (r4.xyz * r3.xyz);
    r3.xyz = (r5.www * r3.xyz);
    r3.xyz = (r3.xyz * _def_c35.www + r7.xyz);
    r4.xyz = ((-(r3.xyz)) + _def_c33.xxx);
    vec3 _nrm_s_74 = _in_l7.xyz;
    vec4 _nrm_v_74 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_74, _nrm_s_74));
    r6.xyz = _nrm_v_74.xyz;
    r0.z = clamp(dot(ps_c[12].xyz, r6.xyz), float(0.0), float(1.0));
    r1.w = ps_pow(r0.z, ps_c[27].y);
    r6.xyz = (r1.www * ps_c[16].xyz);
    r5.xyz = (r5.yyy * r6.xyz);
    r5.xyz = (r5.www * r5.xyz);
    r5.xyz = (r5.xyz * ps_c[26].xyz);
    r4.xyz = (r4.xyz * r5.xyz);
    r4.xyz = (r4.xyz * ps_c[29].xxx);
    r3.xyz = (r4.xyz * _def_c35.www + r3.xyz);
    r0.w = _def_c33.z;
    r2.xy = ps_c[7].xy;
    r0.xyz = (r0.xyw + r2.xyz);
    r2.x = dot(r0.xyz, ps_c[17].xyz);
    r2.y = dot(r0.xyz, ps_c[18].xyz);
    r2.z = dot(r0.xyz, ps_c[19].xyz);
    vec3 _nrm_s_90 = r2.xyz;
    vec4 _nrm_v_90 = r2.xyzw * ps_rsq(dot(_nrm_s_90, _nrm_s_90));
    r0.xyz = _nrm_v_90.xyz;
    r0.x = dot(r0.xyz, r1.xyz);
    r0.x = (abs(r0.x) * _def_c33.w + (-(_def_c33.z)));
    r1.x = ps_pow(r0.x, ps_c[28].x);
    r0.xyz = (r1.xxx * ps_c[8].xyz);
    r0.xyz = (r5.www * r0.xyz);
    r0.xyz = (r0.xyz * ps_c[31].xyz + r3.xyz);
    r0.w = (_def_c33.x + (-(_in_l6.z)));
    r1.xyz = (r0.www * ps_c[30].xyz);
    r0.xyz = (r0.xyz * _in_l6.zzz + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[23].xxx);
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
