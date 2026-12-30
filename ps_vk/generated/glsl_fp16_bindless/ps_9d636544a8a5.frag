#version 450
// PS_9d636544a8a5  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[10]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c10 = vec4(1.0, 0.0, 0.100000001, 0.5);
const vec4 _def_c11 = vec4(0.200000003, 0.833333313, 1.0, 1.5);
const vec4 _def_c12 = vec4(0.300000012, 0.699999988, 1.70000005, 0.0);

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
    r0.xyz = (_def_c10.xxy * _in_l3.xyx);
    r0.w = ps_c[4].x;
    r0 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r0.xy, r0.w)));
    oC0.w = float((float16_t(r0.w) * float16_t(_in_l0.y)));
    r1.xyz = (ps_c[1].xyz * _in_l4.yyy);
    r1.xyz = (ps_c[0].xyz * _in_l4.xxx + r1.xyz);
    r1.xyz = (ps_c[2].xyz * _in_l4.zzz + r1.xyz);
    vec3 _nrm_s_7 = r1.xyz;
    vec4 _nrm_v_7 = r1.xyzw * ps_rsq(dot(_nrm_s_7, _nrm_s_7));
    r2.xyz = _nrm_v_7.xyz;
    r0.w = dot(r2.xyz, ps_c[9].xyz);
    r1.x = clamp(r0.w, float(0.0), float(1.0));
    r0.w = float((float16_t(r0.w) + float16_t(_def_c11.x)));
    r2.x = max(_def_c10.z, r1.x);
    r1.x = ((-(r2.x)) + _def_c10.x);
    r1.y = ps_rcp(_in_l6.w);
    r1.z = (_in_l6.z * r1.y + (-(ps_c[7].x)));
    r1.yw = (r1.yy * _in_l6.xy);
    r1.x = (ps_c[7].y * (-(r1.x)) + r1.z);
    r2.xy = (r1.yw * _def_c10.ww + _def_c10.ww);
    r1.yz = (r1.yw * r1.yw);
    r2.z = ((-(r2.y)) + _def_c10.x);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xz);
    r1.x = ((-(r1.x)) + r2.x);
    r1.x = ((r1.x >= float(0.0)) ? (_def_c10.x) : (_def_c10.y));
    r1.yz = clamp((r1.yz * (-(r1.yz)) + _def_c10.xx), vec2(0.0), vec2(1.0));
    r1.y = (r1.y * (-(r1.z)) + _def_c10.x);
    r1.x = (r1.x + r1.y);
    r1.y = float((float16_t(r0.w) * float16_t(_def_c11.y)));
    r0.w = float(clamp((float16_t(r0.w) * float16_t(_def_c11.y) + float16_t(_def_c11.z)), float16_t(0.0), float16_t(1.0)));
    r2.x = float(max(float16_t(r1.y), float16_t(_def_c10.y)));
    r1.x = float((float16_t(r1.x) * float16_t(r2.x)));
    r0.w = float((float16_t(r0.w) * float16_t(_def_c12.x) + float16_t(_def_c12.y)));
    r1.yzw = vec3((f16vec3(r0.www) * f16vec3(ps_c[6].xyz)));
    r2.xyz = vec3((f16vec3(ps_c[5].xyz) * f16vec3(r1.xxx) + f16vec3(r1.yzw)));
    r1.xyz = vec3((f16vec3(r1.yzw) * f16vec3(_def_c11.www) + f16vec3(r2.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r2.xyz = (_def_c10.xxy * _in_l3.zwx);
    r2.w = ps_c[4].x;
    r2 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_def_c12.zzz)));
    r0.xyz = vec3((f16vec3(r2.www) * f16vec3(r1.xyz) + f16vec3(r0.xyz)));
    r0.w = float((float16_t(r2.w) * float16_t(_in_l0.z) + (-(float16_t(r2.w)))));
    r0.w = float((float16_t(r0.w) + float16_t(_def_c10.x)));
    r1.x = float(((-(float16_t(r0.w))) + float16_t(_def_c10.x)));
    r1.xyz = vec3((f16vec3(r1.xxx) * f16vec3(ps_c[8].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[3].xxx)));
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
