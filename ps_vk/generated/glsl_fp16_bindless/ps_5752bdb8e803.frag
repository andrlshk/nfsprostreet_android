#version 450
// PS_5752bdb8e803  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[7]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c7 = vec4(-0.0187292993, 0.0742610022, 1.57072878, 0.636619747);
const vec4 _def_c8 = vec4(2.0, -1.0, 1.0, -0.212114394);
const vec4 _def_c9 = vec4(-1.0, -1.0, -2.0, 0.0039138943);
const vec4 _def_c10 = vec4(-2.0, 3.14159274, 0.159154937, 1.0);
const vec4 _def_c11 = vec4(0.5, 0.25, 0.0, 0.0);
const vec4 _def_c12 = vec4(0.0, 0.0, 1.0, 0.209999993);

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
f16vec3 ps_nrm16(f16vec3 v) {
    float d = dot(vec3(v), vec3(v));
    return f16vec3((d > 0.0) ? (vec3(v) * inversesqrt(d)) : vec3(0.0));
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy);
    r0 = (r0.xyzw * _def_c8.xxxx + _def_c8.yyyy);
    r2.w = dot(r0.xyzw, ps_c[0].xyzw);
    r1 = (r1.xyzw * _def_c8.xxxx + _def_c8.yyyy);
    r2.x = dot(r1.xyzw, ps_c[1].xyzw);
    r2.x = (r2.w + r2.x);
    r2.x = (r2.x + ps_c[6].x);
    r2.w = dot(r0.xyzw, ps_c[2].xyzw);
    r0.x = dot(r0.xyzw, ps_c[4].xyzw);
    r0.y = dot(r1.xyzw, ps_c[3].xyzw);
    r0.z = dot(r1.xyzw, ps_c[5].xyzw);
    r2.w = (r2.w + r0.y);
    r2.z = (r2.w + ps_c[6].y);
    r2.w = (r0.x + r0.z);
    r2.y = (r2.w + ps_c[6].z);
    r0.xyz = (r2.xyz * _def_c9.www + _def_c9.xyz);
    r0.xyz = (r0.xyz * _def_c12.www + _def_c12.xyz);
    vec3 _nrm_s_18 = _in_l4.xyz;
    vec4 _nrm_v_18 = _in_l4.xyzw * ps_rsq(dot(_nrm_s_18, _nrm_s_18));
    r1.xyz = _nrm_v_18.xyz;
    r0.w = dot((-(r1.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r1.xyz)));
    r0.w = (dot(r0.xy, r0.xy) + _def_c12.x);
    r0.w = ps_rsq(r0.w);
    r0.xy = (r0.xy * r0.ww);
    r0.w = (dot(_in_l6.xy, r0.xy) + _def_c12.x);
    r1.x = abs(r0.w);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c12.x) : (_def_c12.z));
    r1.y = (r1.x * _def_c7.x + _def_c7.y);
    r1.y = (r1.y * r1.x + _def_c8.w);
    r1.y = (r1.y * r1.x + _def_c7.z);
    r1.x = ((-(r1.x)) + _def_c8.z);
    r1.x = ps_rsq(r1.x);
    r1.x = ps_rcp(r1.x);
    r1.x = (r1.y * r1.x);
    r1.y = (r1.x * _def_c10.x + _def_c10.y);
    r0.w = (r1.y * r0.w + r1.x);
    r1.x = (r0.w * _def_c10.z);
    r0.w = (r0.w * (-(_def_c10.z)) + _def_c10.w);
    r2.x = (_in_l6.y * _def_c8.y);
    r2.y = (_in_l6.x * _def_c8.z);
    r0.x = (dot(r2.xy, r0.xy) + _def_c12.x);
    r0.x = ((r0.x >= float(0.0)) ? (r1.x) : (r0.w));
    r0.w = ((r0.z >= float(0.0)) ? (_def_c12.x) : (_def_c12.z));
    r0.z = abs(r0.z);
    r1.x = (r0.z * _def_c7.x + _def_c7.y);
    r1.x = (r1.x * r0.z + _def_c8.w);
    r1.x = (r1.x * r0.z + _def_c7.z);
    r0.z = ((-(r0.z)) + _def_c8.z);
    r0.z = ps_rsq(r0.z);
    r0.z = ps_rcp(r0.z);
    r0.z = (r1.x * r0.z);
    r1.x = (r0.z * _def_c10.x + _def_c10.y);
    r0.z = (r1.x * r0.w + r0.z);
    r0.y = (r0.z * _def_c7.w);
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r0.xy)));
    r0.w = float((float16_t(r0.w) * float16_t(r0.w)));
    r0.w = float((float16_t(r0.w) * float16_t(r0.w)));
    r0.w = float((float16_t(r0.w) * float16_t(_def_c11.x) + float16_t(_def_c11.y)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www)));
    r0.w = float(float16_t(_in_l3.z));
    oC0 = vec4(f16vec4(r0.xyzw));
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
