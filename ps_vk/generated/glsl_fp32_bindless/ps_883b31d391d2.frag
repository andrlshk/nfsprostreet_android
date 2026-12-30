#version 450
// PS_883b31d391d2  profile=ps_2_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[11]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 1) uniform textureCube g_texcube[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 1) in vec4 _in_l1;
layout(location = 3) in vec4 _in_l3;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 9) in vec4 _in_l9;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c11 = vec4(0.0, 1.0, 4.0, 0.00999999978);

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
    r0.xyz = _in_l0.xyz;
    r1.xyz = mix(_in_l1.www, r0.xyz, ps_c[8].xxx);
    r0.xzw = _in_l3.xzw;
    r0.y = _in_l9.x;
    vec3 _nrm_s_4 = _in_l6.xyz;
    vec4 _nrm_v_4 = _in_l6.xyzw * ps_rsq(dot(_nrm_s_4, _nrm_s_4));
    r2.xyz = _nrm_v_4.xyz;
    vec3 _nrm_s_5 = _in_l5.xyz;
    vec4 _nrm_v_5 = _in_l5.xyzw * ps_rsq(dot(_nrm_s_5, _nrm_s_5));
    r3.xyz = _nrm_v_5.xyz;
    r1.w = dot((-(r3.xyz)), r2.xyz);
    r1.w = (r1.w + r1.w);
    r2.xyz = (r2.xyz * (-(r1.www)) + (-(r3.xyz)));
    r3.x = dot(r2.xyz, ps_c[0].xyz);
    r3.y = dot(r2.xyz, ps_c[1].xyz);
    r3.z = dot(r2.xyz, ps_c[2].xyz);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r0.xy, r0.w);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r3 = texture(samplerCube(g_texcube[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r3.xyz);
    r1.xyz = (r1.xyz * r0.xyz);
    r2.w = min(ps_c[10].x, r0.w);
    r3.w = clamp((r4.w * _def_c11.z), float(0.0), float(1.0));
    r1.w = (r0.w * r3.w);
    r0 = (_in_l0.xyzw * r4.xyzw + (-(_in_l0.xyzw)));
    r0 = (ps_c[8].wwww * r0.xyzw + _in_l0.xyzw);
    r5 = mix(r0.xyzw, r1.xyzw, r2.wwww);
    r0.xyz = (r5.xyz * _in_l3.zzz);
    r0.w = max(r4.w, _def_c11.x);
    r2.w = min(ps_c[8].w, r4.w);
    r3.w = min(ps_c[8].y, r0.w);
    r1.x = min(ps_c[8].z, r0.w);
    r0.w = ((-(r3.w)) + _def_c11.y);
    r2.w = ((-(r2.w)) + _def_c11.y);
    r0.w = (r0.w * r2.w);
    r3.w = clamp(dot(r2.xyz, ps_c[4].xyz), float(0.0), float(1.0));
    r1.y = ps_pow(r3.w, ps_c[9].y);
    r0.w = (r0.w * r1.y);
    r2.xyz = ps_c[7].xyz;
    r1.yzw = (r2.zyx * r1.yyy + ps_c[6].zyx);
    r1.yzw = (r1.yzw * ps_c[5].zyx);
    r1.yzw = (r0.www * r1.yzw);
    r0.xyz = (r1.wzy * _in_l3.zzz + r0.xyz);
    r0.w = ((-(r1.x)) + _def_c11.y);
    r0.w = (r2.w * r0.w);
    r1.xyz = ((-(r3.xyz)) + ps_c[3].xxx);
    r2.xyz = max(_def_c11.www, r1.xyz);
    r1.x = ps_rcp(r2.x);
    r1.y = ps_rcp(r2.y);
    r1.z = ps_rcp(r2.z);
    r1.xyz = (r3.xyz * r1.xyz);
    r1.xyz = (r1.xyz * _in_l1.xyz);
    r1.xyz = (r0.www * r1.xyz);
    r1.xyz = (r1.xyz * _in_l6.www);
    r0.xyz = (r1.xyz * _in_l3.zzz + r0.xyz);
    r1.xyz = (r0.xyz + ps_c[3].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    r5.xyz = (r0.xyz * r2.xyz);
    oC0 = r5.xyzw;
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
