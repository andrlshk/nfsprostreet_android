#version 450
// PS_b8faa37b5f13  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[19]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 1) uniform textureCube g_texcube[];
layout(set = 1, binding = 2) uniform texture3D g_tex3d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 1) in vec4 _in_l1;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 9) in vec4 _in_l9;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c19 = vec4(2.0, -1.0, 1.0, 0.0);
const vec4 _def_c20 = vec4(-0.00100000005, 3.0999999, 1.5, 9.99999975e-05);
const vec4 _def_c21 = vec4(0.00999999978, 7.0, 0.0, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.x = (_def_c20.x + _in_l7.w);
    r0.x = ((r0.x >= float(0.0)) ? (_def_c19.w) : (_def_c19.z));
    r0.x = (r0.x + ps_c[9].x);
    r0.yzw = (_def_c20.yyy * _in_l4.xyz);
#if PS_VK_GUARD_VOL
    if ((-float(r0.x)) >= 0.0) {
#endif
        r1 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r0.yzw);
        r2 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l4.xyz);
#if PS_VK_GUARD_VOL
    }
#endif
    r0.yzw = (r1.xyz + r2.xyz);
    r0.yzw = (r0.yzw + _def_c19.yyy);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy, _in_l3.w);
    r1.zw = (r1.xy * _def_c19.xx + _def_c19.yy);
    r2.xy = (r1.xy + r1.xy);
    r1.x = (dot(r1.zw, (-(r1.zw))) + _def_c19.z);
    r1.x = ps_rsq(r1.x);
    r2.z = ps_rcp(r1.x);
    r1.xyz = (r2.xyz + _def_c19.yyy);
    r1.w = _in_l4.w;
    r1.w = (r1.w * _in_l0.w);
    r1.xyz = (r1.www * r1.xyz + _def_c19.wwz);
    r2.x = min(ps_c[10].x, r1.w);
    vec3 _nrm_s_19 = r1.xyz;
    vec4 _nrm_v_19 = r1.xyzw * ps_rsq(dot(_nrm_s_19, _nrm_s_19));
    r3.xyz = _nrm_v_19.xyz;
    vec3 _nrm_s_20 = _in_l8.xyz;
    vec4 _nrm_v_20 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_20, _nrm_s_20));
    r1.xyz = _nrm_v_20.xyz;
    vec3 _nrm_s_21 = _in_l9.xyz;
    vec4 _nrm_v_21 = _in_l9.xyzw * ps_rsq(dot(_nrm_s_21, _nrm_s_21));
    r4.xyz = _nrm_v_21.xyz;
    r2.yzw = (r1.zxy * r4.yzx);
    r2.yzw = (r1.yzx * r4.zxy + (-(r2.yzw)));
    r2.yzw = (r3.yyy * r2.yzw);
    r2.yzw = (r3.xxx * r4.xyz + r2.yzw);
    r1.xyz = (r3.zzz * r1.xyz + r2.yzw);
    r0.yzw = (r0.yzw * _in_l7.www + r1.xyz);
    vec3 _nrm_s_28 = r0.yzw;
    vec4 _nrm_v_28 = r0.yzww * ps_rsq(dot(_nrm_s_28, _nrm_s_28));
    r3.xyz = _nrm_v_28.xyz;
    r0.xyz = mix(r1.xyz, r3.xyz, vec3(greaterThanEqual((-(r0.xxx)), vec3(0.0))));
    vec3 _nrm_s_30 = _in_l7.xyz;
    vec4 _nrm_v_30 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_30, _nrm_s_30));
    r3.xyz = _nrm_v_30.xyz;
    r0.w = dot((-(r3.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r3.xyz)));
    r0.x = clamp(dot(r0.xyz, ps_c[3].xyz), float(0.0), float(1.0));
    r1.w = ps_pow(r0.x, ps_c[15].y);
    r0.xyz = ps_c[13].xyz;
    r0.xyz = (r0.xyz * r1.www + ps_c[12].xyz);
    r0.xyz = (r0.xyz * ps_c[6].xyz);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r2.yz = min(ps_c[14].yz, r4.ww);
    r2.yz = ((-(r2.yz)) + _def_c19.zz);
    r0.w = (r1.w * r2.y);
    r0.xyz = (r0.xyz * r0.www);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), _in_l3.xy, _in_l3.w);
    r0.w = (r5.w * (-(r2.x)) + _def_c19.z);
    r1.w = ((-(r0.w)) + _def_c19.z);
    r2.xyw = (r0.xyz * r1.www);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www)));
    r1.w = clamp(dot(ps_c[4].xyz, r1.xyz), float(0.0), float(1.0));
    r6.xyz = (r1.www * ps_c[7].xyz);
    r1.w = clamp(dot(ps_c[3].xyz, r1.xyz), float(0.0), float(1.0));
    r6.xyz = (ps_c[6].xyz * r1.www + r6.xyz);
    r1.w = clamp(dot(ps_c[5].xyz, r1.xyz), float(0.0), float(1.0));
    r6.xyz = (ps_c[8].xyz * r1.www + r6.xyz);
    r5.xyz = (r5.xyz * r6.xyz);
    r5.xyz = (r5.xyz + r5.xyz);
    r2.xyw = (r2.xyw * _def_c21.yyy + r5.xyz);
    r1.w = clamp(dot(r3.xyz, r1.xyz), float(0.0), float(1.0));
    r1.w = (r1.w + _def_c20.w);
    r3.w = ps_pow(r1.w, ps_c[15].x);
    r1.w = min(ps_c[16].x, r3.w);
    r1.w = (r1.w * ps_c[16].z);
    r5.xyz = ps_c[18].xyz;
    r5.xyz = (r1.www * r5.xyz + ps_c[17].xyz);
    r7.xyz = (r6.xyz * r5.xyz + (-(_in_l1.www)));
    r5.xyz = (r6.xyz * r5.xyz);
    r7.xyz = (ps_c[14].xxx * r7.xyz + _in_l1.www);
    r6.xyz = (r6.xyz * r7.xyz);
    r4.xyz = (r4.xyz * r5.xyz + (-(r5.xyz)));
    r4.xyz = (ps_c[14].xxx * r4.xyz + r5.xyz);
    oC0.w = float(float16_t(r4.w));
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].y], g_samp[pc.samp_idx[1].y]), _in_l3.xy, _in_l3.w);
    r5.xyz = (r6.xyz * r5.xyz + (-(r4.xyz)));
    r1.w = min(ps_c[10].x, r5.w);
    r4.xyz = (r1.www * r5.xyz + r4.xyz);
    r1.w = clamp(((-(r1.w)) + _def_c20.z), float(0.0), float(1.0));
    r5.xyz = mix(r2.xyw, r4.xyz, r0.www);
    r2.xyw = (r5.xyz * _in_l3.zzz);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r2.xyw)));
    r1.w = (r2.z * r1.w);
    r2.x = dot((-(r3.xyz)), r1.xyz);
    r2.x = (r2.x + r2.x);
    r1.xyz = (r1.xyz * (-(r2.xxx)) + (-(r3.xyz)));
    r2.x = dot(r1.xyz, ps_c[0].xyz);
    r2.y = dot(r1.xyz, ps_c[1].xyz);
    r2.z = dot(r1.xyz, ps_c[2].xyz);
    r2 = texture(samplerCube(g_texcube[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xyz);
    r1.xyz = vec3(((-(f16vec3(r2.xyz))) + f16vec3(ps_c[11].xxx)));
    r3.xyz = vec3(max(f16vec3(_def_c21.xxx), f16vec3(r1.xyz)));
    r1.x = ps_rcp(r3.x);
    r1.y = ps_rcp(r3.y);
    r1.z = ps_rcp(r3.z);
    r1.xyz = vec3((f16vec3(r2.xyz) * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l1.xyz)));
    r1.xyz = vec3((f16vec3(r1.www) * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r0.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[11].xxx)));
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
