#version 450
// PS_d6411da6e206  profile=ps_3_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[20]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 1) uniform textureCube g_texcube[];
layout(set = 1, binding = 2) uniform texture3D g_tex3d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 1) in vec4 _in_l1;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 9) in vec4 _in_l9;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c20 = vec4(2.0, -1.0, 1.0, 0.0);
const vec4 _def_c21 = vec4(-0.00100000005, 3.0999999, 1.5, 0.100000001);
const vec4 _def_c22 = vec4(0.5, 9.99999975e-05, 0.00999999978, 7.0);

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
    r0.xy = (_def_c22.xx * _in_l5.xy);
    r0.z = ps_rcp(_in_l5.w);
    r0.xy = (r0.xy * r0.zz + _def_c22.xx);
    r0.z = (_in_l5.z * r0.z + (-(ps_c[15].x)));
    r0.w = ((-(r0.y)) + _def_c20.z);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r0.xw);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy, _in_l3.w);
    r0.xy = (r2.xy * _def_c20.xx + _def_c20.yy);
    r1.yz = (r2.xy + r2.xy);
    r0.x = (dot(r0.xy, (-(r0.xy))) + _def_c20.z);
    r0.x = ps_rsq(r0.x);
    r1.w = ps_rcp(r0.x);
    r0.xyw = (r1.yzw + _def_c20.yyy);
    r1.w = _in_l4.w;
    r1.y = (r1.w * _in_l0.w);
    r0.xyw = (r1.yyy * r0.xyw + _def_c20.wwz);
    r2.x = min(ps_c[10].x, r1.y);
    vec3 _nrm_s_17 = r0.xyw;
    vec4 _nrm_v_17 = r0.xyww * ps_rsq(dot(_nrm_s_17, _nrm_s_17));
    r3.xyz = _nrm_v_17.xyz;
    vec3 _nrm_s_18 = _in_l8.xyz;
    vec4 _nrm_v_18 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_18, _nrm_s_18));
    r4.xyz = _nrm_v_18.xyz;
    vec3 _nrm_s_19 = _in_l9.xyz;
    vec4 _nrm_v_19 = _in_l9.xyzw * ps_rsq(dot(_nrm_s_19, _nrm_s_19));
    r5.xyz = _nrm_v_19.xyz;
    r0.xyw = (r4.zxy * r5.yzx);
    r0.xyw = (r4.yzx * r5.zxy + (-(r0.xyw)));
    r0.xyw = (r3.yyy * r0.xyw);
    r0.xyw = (r3.xxx * r5.xyz + r0.xyw);
    r0.xyw = (r3.zzz * r4.xyz + r0.xyw);
    r1.y = clamp(dot(ps_c[3].xyz, r0.xyw), float(0.0), float(1.0));
    r1.z = clamp(r1.y, float(0.0), float(1.0));
    r2.yzw = (r1.yyy * ps_c[6].xyz);
    r3.x = max(_def_c21.w, r1.z);
    r1.y = ((-(r3.x)) + _def_c20.z);
    r0.z = (ps_c[15].y * (-(r1.y)) + r0.z);
    r0.z = (r1.x + (-(r0.z)));
    r0.z = ((r0.z >= float(0.0)) ? (_def_c20.z) : (_def_c20.w));
    r0.z = clamp((r0.z + _def_c22.x), float(0.0), float(1.0));
    r1.x = clamp(dot(ps_c[4].xyz, r0.xyw), float(0.0), float(1.0));
    r1.xyz = (r1.xxx * ps_c[7].xyz);
    r1.xyz = (r2.yzw * r0.zzz + r1.xyz);
    r0.z = (r0.z + (-(_def_c22.x)));
    r1.w = clamp(dot(ps_c[5].xyz, r0.xyw), float(0.0), float(1.0));
    r1.xyz = (ps_c[8].xyz * r1.www + r1.xyz);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), _in_l3.xy, _in_l3.w);
    r2.yzw = (r1.xyz * r3.xyz);
    r1.w = (r3.w * (-(r2.x)) + _def_c20.z);
    r2.xyz = (r2.yzw + r2.yzw);
    r3.xyz = (_def_c21.yyy * _in_l4.xyz);
    r3 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r3.xyz);
    r4 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l4.xyz);
    r3.xyz = (r3.xyz + r4.xyz);
    r3.xyz = (r3.xyz + _def_c20.yyy);
    r3.xyz = (r3.xyz * _in_l7.www + r0.xyw);
    vec3 _nrm_s_50 = r3.xyz;
    vec4 _nrm_v_50 = r3.xyzw * ps_rsq(dot(_nrm_s_50, _nrm_s_50));
    r4.xyz = _nrm_v_50.xyz;
    r2.w = (_def_c21.x + _in_l7.w);
    r2.w = ((r2.w >= float(0.0)) ? (_def_c20.w) : (_def_c20.z));
    r2.w = (r2.w + ps_c[9].x);
    r3.xyz = mix(r0.xyw, r4.xyz, vec3(greaterThanEqual((-(r2.www)), vec3(0.0))));
    vec3 _nrm_s_55 = _in_l7.xyz;
    vec4 _nrm_v_55 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_55, _nrm_s_55));
    r4.xyz = _nrm_v_55.xyz;
    r2.w = dot((-(r4.xyz)), r3.xyz);
    r2.w = (r2.w + r2.w);
    r3.xyz = (r3.xyz * (-(r2.www)) + (-(r4.xyz)));
    r2.w = clamp(dot(r3.xyz, ps_c[3].xyz), float(0.0), float(1.0));
    r3.x = ps_pow(r2.w, ps_c[16].y);
    r5.xyz = ps_c[13].xyz;
    r3.yzw = (r5.xyz * r3.xxx + ps_c[12].xyz);
    r3.yzw = (r3.yzw * ps_c[6].xyz);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r6.xy = min(ps_c[14].yz, r5.ww);
    r6.xy = ((-(r6.xy)) + _def_c20.zz);
    r2.w = (r3.x * r6.x);
    r3.xyz = (r3.yzw * r2.www);
    r2.w = ((-(r1.w)) + _def_c20.z);
    r6.xzw = (r3.xyz * r2.www);
    r3.xyz = (r1.www * r3.xyz);
    r2.xyz = (r6.xzw * _def_c22.www + r2.xyz);
    r2.w = clamp(dot(r4.xyz, r0.xyw), float(0.0), float(1.0));
    r2.w = (r2.w + _def_c22.y);
    r3.w = ps_pow(r2.w, ps_c[16].x);
    r2.w = min(ps_c[17].x, r3.w);
    r2.w = (r2.w * ps_c[17].z);
    r7.xyz = ps_c[19].xyz;
    r6.xzw = (r2.www * r7.xyz + ps_c[18].xyz);
    r7.xyz = (r1.xyz * r6.xzw + (-(_in_l1.www)));
    r6.xzw = (r1.xyz * r6.xzw);
    r7.xyz = (ps_c[14].xxx * r7.xyz + _in_l1.www);
    r1.xyz = (r1.xyz * r7.xyz);
    r5.xyz = (r5.xyz * r6.xzw + (-(r6.xzw)));
    r5.xyz = (ps_c[14].xxx * r5.xyz + r6.xzw);
    oC0.w = r5.w;
    r7 = texture(sampler2D(g_tex2d[pc.tex_idx[1].y], g_samp[pc.samp_idx[1].y]), _in_l3.xy, _in_l3.w);
    r1.xyz = (r1.xyz * r7.xyz + (-(r5.xyz)));
    r2.w = min(ps_c[10].x, r7.w);
    r1.xyz = (r2.www * r1.xyz + r5.xyz);
    r2.w = clamp(((-(r2.w)) + _def_c21.z), float(0.0), float(1.0));
    r5.xyz = mix(r2.xyz, r1.xyz, r1.www);
    r1.xyz = (r5.xyz * _in_l3.zzz);
    r0.z = (r0.z + r0.z);
    r2.xyz = (r3.xyz * _in_l3.zzz);
    r1.xyz = (r2.xyz * r0.zzz + r1.xyz);
    r0.z = (r6.y * r2.w);
    r2.x = dot((-(r4.xyz)), r0.xyw);
    r2.x = (r2.x + r2.x);
    r0.xyw = (r0.xyw * (-(r2.xxx)) + (-(r4.xyz)));
    r2.x = dot(r0.xyw, ps_c[0].xyz);
    r2.y = dot(r0.xyw, ps_c[1].xyz);
    r2.z = dot(r0.xyw, ps_c[2].xyz);
    r2 = texture(samplerCube(g_texcube[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xyz);
    r0.xyw = ((-(r2.xyz)) + ps_c[11].xxx);
    r3.xyz = max(_def_c22.zzz, r0.xyw);
    r0.x = ps_rcp(r3.x);
    r0.y = ps_rcp(r3.y);
    r0.w = ps_rcp(r3.z);
    r0.xyw = (r2.xyz * r0.xyw);
    r0.xyw = (r0.xyw * _in_l1.xyz);
    r0.xyz = (r0.zzz * r0.xyw);
    r0.xyz = (r1.www * r0.xyz);
    r0.xyz = (r0.xyz * _in_l8.www);
    r0.xyz = (r0.xyz * _in_l3.zzz + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[11].xxx);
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
