#version 450
// PS_fef838f6a7f9  profile=ps_3_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[32]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c32 = vec4(1.0, 0.0, 0.25, 0.5);
const vec4 _def_c33 = vec4(0.5, -0.25, -0.75, -0.125);
const vec4 _def_c34 = vec4(0.5, 0.5625, 2.0, -1.0);
const vec4 _def_c35 = vec4(0.5, 0.625, -0.625, -0.0625);
const vec4 _def_c36 = vec4(2.20000005, 1.5, 0.100000001, 10.0);
const vec4 _def_c37 = vec4(0.212500006, 0.715399981, 0.0720999986, 40.0);
const vec4 _def_c38 = vec4(0.300000012, 0.699999988, 10.0, 1.0);
const vec4 _def_c39 = vec4(0.588235319, 0.0, 0.0, 0.0);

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
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 r6 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xy = (_def_c35.zw + _in_l3.yy);
    r0.z = (r0.x * _def_c34.x + _def_c34.y);
    r0.x = ((r0.x >= float(0.0)) ? (r0.z) : (r0.y));
    r0.yz = (_def_c33.xx * _in_l3.xy);
    r1 = (_def_c33.yzww + _in_l3.xxxy);
    r0.x = ((r1.w >= float(0.0)) ? (r0.x) : (r0.z));
    r0.z = (r1.y * _def_c35.x + _def_c35.y);
    r0.z = ((r1.y >= float(0.0)) ? (r0.z) : (r1.z));
    r0.y = ((r1.x >= float(0.0)) ? (r0.z) : (r0.y));
    r0.z = (r0.x * _def_c35.x + _def_c35.y);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.yz);
    r0 = (r0.xyzw * _def_c34.zzzz + _def_c34.wwww);
    r1.w = dot(ps_c[16].xyzw, r0.xyzw);
    r1.x = ((r1.x >= float(0.0)) ? (_def_c32.x) : (_def_c32.y));
    r2.x = ((-(_def_c33.z)) + (-(_in_l3.x)));
    r2.x = ((r2.x >= float(0.0)) ? (_def_c32.x) : (_def_c32.y));
    r1.x = (r1.x * r2.x);
    r2.x = ((-(ps_c[0].x)) + _in_l3.y);
    r2.x = ((r2.x >= float(0.0)) ? (_def_c32.x) : (_def_c32.y));
    r1.x = (r1.x * r2.x);
    r2.x = (ps_c[1].x + (-(_in_l3.y)));
    r2.x = ((r2.x >= float(0.0)) ? (_def_c32.x) : (_def_c32.y));
    r1.x = (r1.x * r2.x);
    r1.y = dot(ps_c[6].xyzw, r0.xyzw);
    r1.z = dot(ps_c[11].xyzw, r0.xyzw);
    r0.xy = _def_c32.zy;
    r0.xy = ((-(r0.xy)) + _in_l3.xy);
    r0.zw = (r0.xy * _def_c32.xw + _def_c32.wz);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.zw);
    r2 = (r2.xyzw * _def_c34.zzzz + _def_c34.wwww);
    r0.z = dot(ps_c[19].xyzw, r2.xyzw);
    r3.xy = (r0.xy * _def_c32.xw + _def_c32.wy);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r3.xy);
    r3 = (r3.xyzw * _def_c34.zzzz + _def_c34.wwww);
    r0.w = dot(ps_c[20].xyzw, r3.xyzw);
    r4.xy = (r0.xy * abs(_def_c34.wx));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xy);
    r4 = (r4.xyzw * _def_c34.zzzz + _def_c34.wwww);
    r5.x = dot(ps_c[18].xyzw, r4.xyzw);
    r0.xy = (r0.xy * _def_c32.xw + _def_c32.yz);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.xy);
    r6 = (r6.xyzw * _def_c34.zzzz + _def_c34.wwww);
    r0.x = dot(ps_c[17].xyzw, r6.xyzw);
    r0.x = (r1.w + r0.x);
    r0.x = (r5.x + r0.x);
    r0.x = (r0.z + r0.x);
    r0.z = (r0.w + r0.x);
    r0.w = dot(ps_c[7].xyzw, r6.xyzw);
    r0.w = (r1.y + r0.w);
    r5.x = dot(ps_c[8].xyzw, r4.xyzw);
    r0.w = (r0.w + r5.x);
    r5.x = dot(ps_c[12].xyzw, r6.xyzw);
    r5.x = (r1.z + r5.x);
    r4.x = dot(ps_c[13].xyzw, r4.xyzw);
    r4.x = (r5.x + r4.x);
    r4.y = dot(ps_c[9].xyzw, r2.xyzw);
    r0.w = (r0.w + r4.y);
    r2.x = dot(ps_c[14].xyzw, r2.xyzw);
    r2.x = (r4.x + r2.x);
    r2.y = dot(ps_c[10].xyzw, r3.xyzw);
    r0.x = (r0.w + r2.y);
    r0.w = dot(ps_c[15].xyzw, r3.xyzw);
    r0.y = (r2.x + r0.w);
    r0.xyz = clamp(mix(r0.xyz, r1.yzw, vec3(greaterThanEqual((-(r1.xxx)), vec3(0.0)))), vec3(0.0), vec3(1.0));
    r0.xyz = r0.xyz;
    r1.x = ps_log(r0.x);
    r1.y = ps_log(r0.y);
    r1.z = ps_log(r0.z);
    r0.xyz = (r1.xyz * _def_c36.xxx);
    r1.x = exp2(r0.x);
    r1.y = exp2(r0.y);
    r1.z = exp2(r0.z);
    r0.xyz = (r1.xyz * ps_c[2].xyz);
    vec3 _nrm_s_73 = _in_l6.xyz;
    vec4 _nrm_v_73 = _in_l6.xyzw * ps_rsq(dot(_nrm_s_73, _nrm_s_73));
    r1.xyz = _nrm_v_73.xyz;
    r0.w = clamp(dot(ps_c[23].xyz, r1.xyz), float(0.0), float(1.0));
    r1.w = clamp(dot(ps_c[21].xyz, r1.xyz), float(0.0), float(1.0));
    r2.x = ps_pow(r1.w, _def_c36.y);
    r1.x = clamp(dot(ps_c[22].xyz, r1.xyz), float(0.0), float(1.0));
    r1.x = (r1.x * r1.x);
    r1.xyz = (r1.xxx * ps_c[26].xyz);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy);
    r1.xyz = (r1.xyz * r3.zzz);
    r1.xyz = (ps_c[25].xyz * r2.xxx + r1.xyz);
    r1.xyz = (ps_c[27].xyz * r0.www + r1.xyz);
    r0.w = (r3.w * _def_c38.x + _def_c38.y);
    r2.xyz = (r1.xyz * _def_c36.zzz);
    r1.w = dot(_def_c37.xyz, r2.xyz);
    r1.xyz = (r1.xyz * _def_c36.zzz + (-(r1.www)));
    r1.xyz = (ps_c[31].xxx * r1.xyz + r1.www);
    r1.xyz = (r1.xyz * _in_l5.xyz);
    r1.xyz = (r0.xyz * r1.xyz);
    r1.xyz = (r3.xxx * r1.xyz);
    r1.xyz = (r1.xyz * _def_c36.www);
    vec3 _nrm_s_93 = _in_l4.xyz;
    vec4 _nrm_v_93 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_93, _nrm_s_93));
    r2.xyz = _nrm_v_93.xyz;
    r1.w = clamp(dot(ps_c[24].xyz, r2.xyz), float(0.0), float(1.0));
    r2.x = clamp(dot(ps_c[21].xyz, r2.xyz), float(0.0), float(1.0));
    r3.z = ps_pow(r2.x, ps_c[29].y);
    r2.xyz = (r3.zzz * ps_c[3].xyz);
    r2.xyz = (r3.www * r2.xyz);
    r2.xyz = (r3.xxx * r2.xyz);
    r2.xyz = (r3.yyy * r2.xyz);
    r1.xyz = (r1.xyz * r0.www + r2.xyz);
    r0.w = ps_pow(r1.w, ps_c[29].y);
    r2.xyz = (r0.www * ps_c[4].xyz);
    r2.xyz = (r3.www * r2.xyz);
    r2.xyz = (r3.xxx * r2.xyz);
    r2.xyz = (r3.yyy * r2.xyz);
    r1.xyz = (r2.xyz * r3.xxx + r1.xyz);
    r2.xyz = (r0.xyz * r3.xxx);
    r0.w = (_def_c33.x + (-(_in_l3.y)));
    r3.y = ((-(r3.y)) + (-(_def_c34.w)));
    r3.z = _def_c32.y;
    r3.yz = mix(r3.zy, r3.yz, vec2(greaterThanEqual(r0.ww, vec2(0.0))));
    r0.w = max(r3.z, _def_c32.y);
    r1.w = min(_def_c36.z, r0.w);
    r0.w = (r1.w * (-(_def_c38.z)) + _def_c38.w);
    r2.w = ((-(r3.y)) + (-(_def_c34.w)));
    r0.w = (r0.w * r2.w);
    r2.xyz = (r2.xyz * ps_c[29].zzz);
    r1.xyz = (r1.xyz * r0.www + r2.xyz);
    r2.xyz = (r0.xyz * ps_c[28].xyz);
    r1.xyz = (r3.yyy * r2.xyz + r1.xyz);
    r0.w = (r1.w * _def_c37.w);
    r0.xyz = (r0.xyz * ps_c[5].xyz);
    r0.xyz = (r3.xxx * r0.xyz);
    r0.xyz = (r0.www * r0.xyz + r1.xyz);
    r0.w = dot(_def_c37.xyz, r0.xyz);
    r1.xyz = mix(r0.www, r0.xyz, ps_c[30].yyy);
    r0.x = ps_log(r1.x);
    r0.y = ps_log(r1.y);
    r0.z = ps_log(r1.z);
    r0.xyz = (r0.xyz * _def_c39.xxx);
    oC0.x = exp2(r0.x);
    oC0.y = exp2(r0.y);
    oC0.z = exp2(r0.z);
    oC0.w = (-(_def_c34.w));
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
