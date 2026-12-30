#version 450
// PS_15153b3f72bc  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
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
layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c11 = vec4(0.00425531901, 1.0, 3.5, 5.69999981);
const vec4 _def_c12 = vec4(-2.70000005, 2.70000005, 0.5, -0.400000006);
const vec4 _def_c13 = vec4(2.47000003, 0.0, 2.0, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.xyz = (ps_c[9].xyz + (-(_in_l6.xyz)));
    r0.w = dot(r0.xyz, r0.xyz);
    r0.w = ps_rsq(r0.w);
    r1.x = ps_rcp(r0.w);
    r0.xyz = (r0.xyz * r0.www);
    r0.w = clamp((r1.x * (-(_def_c11.x)) + _def_c11.y), float(0.0), float(1.0));
    r0.w = (r0.w * r0.w);
    r0.w = (r0.w * _def_c11.z);
    r1.x = clamp(dot(r0.xyz, (-(ps_c[7].xyz))), float(0.0), float(1.0));
    r2.x = ps_pow(r1.x, _def_c11.w);
    r0.w = (r0.w * r2.x);
    r1.x = min(r0.w, _def_c12.y);
    r1.yzw = (ps_c[1].xyz * _in_l5.yyy);
    r1.yzw = (ps_c[0].xyz * _in_l5.xxx + r1.yzw);
    r1.yzw = (ps_c[2].xyz * _in_l5.zzz + r1.yzw);
    r0.w = dot(r0.xyz, r1.yzw);
    r0.w = clamp(abs(r0.w), float(0.0), float(1.0));
    r0.w = (r1.x * r0.w);
    r1.x = dot(r0.xyz, ps_c[10].xyz);
    r0.x = dot(r0.xyz, (-(ps_c[5].xyz)));
    r0.y = float(((-abs(float16_t(r1.x))) + float16_t(_def_c11.y)));
    r0.z = (r1.x + _def_c11.y);
    r1.x = float((float16_t(r0.y) * float16_t(r0.y)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(r1.x) + float16_t(_def_c12.w)), float16_t(0.0), float16_t(1.0)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c13.x)));
    r0.y = float((float16_t(r0.w) * float16_t(r0.y)));
    r0.w = (r0.z * _def_c12.z);
    r0.x = (r0.x + _def_c11.y);
    r0.z = (r0.x * _def_c12.z);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r0.zw);
    r0.xyz = vec3((f16vec3(r0.yyy) * f16vec3(r2.xyz)));
    r2.xyz = (ps_c[8].xyz + (-(_in_l6.xyz)));
    r0.w = dot(r2.xyz, r2.xyz);
    r0.w = ps_rsq(r0.w);
    r1.x = ps_rcp(r0.w);
    r2.xyz = (r2.xyz * r0.www);
    r0.w = float(clamp((float16_t(r1.x) * (-(float16_t(_def_c11.x))) + float16_t(_def_c11.y)), float16_t(0.0), float16_t(1.0)));
    r0.w = float((float16_t(r0.w) * float16_t(r0.w)));
    r0.w = float((float16_t(r0.w) * float16_t(_def_c11.z)));
    r1.x = clamp(dot(r2.xyz, (-(ps_c[6].xyz))), float(0.0), float(1.0));
    r2.w = ps_pow(r1.x, _def_c11.w);
    r1.x = float((float16_t(r0.w) * float16_t(r2.w)));
    r0.w = float((float16_t(r2.w) * float16_t(r0.w) + float16_t(_def_c12.x)));
    r0.w = float(((float16_t(r0.w) >= float16_t(0.0)) ? (float16_t(_def_c12.y)) : (float16_t(r1.x))));
    r1.x = float(dot(f16vec3(r2.xyz), f16vec3(r1.yzw)));
    r1.x = float(clamp(abs(float16_t(r1.x)), float16_t(0.0), float16_t(1.0)));
    r0.w = float((float16_t(r0.w) * float16_t(r1.x)));
    r1.x = dot(r2.xyz, ps_c[10].xyz);
    r1.y = dot(r2.xyz, (-(ps_c[3].xyz)));
    r1.z = ((-abs(r1.x)) + _def_c11.y);
    r1.x = (r1.x + _def_c11.y);
    r1.w = (r1.z * r1.z);
    r1.z = float(clamp((float16_t(r1.z) * float16_t(r1.w) + float16_t(_def_c12.w)), float16_t(0.0), float16_t(1.0)));
    r1.z = float((float16_t(r1.z) * float16_t(_def_c13.x)));
    r0.w = float((float16_t(r0.w) * float16_t(r1.z)));
    r1.z = (r1.x * _def_c12.z);
    r1.y = (r1.y + _def_c11.y);
    r1.x = (r1.y * _def_c12.z);
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r1.xz)));
    r0.xyz = vec3((f16vec3(r0.www) * f16vec3(r1.xyz) + f16vec3(r0.xyz)));
    r1.xyz = vec3(max(f16vec3(r0.xyz), f16vec3(_def_c13.yyy)));
    r0.xyz = vec3(min(f16vec3(r1.xyz), f16vec3(_def_c13.zzz)));
    r0.xyz = vec3((f16vec3(r0.xyz) + f16vec3(_in_l0.xyz)));
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy)));
    r1.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r0 = texture(samplerCube(g_texcube[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l4.xyz);
    r2.x = float(clamp(float16_t(r1.w), float16_t(0.0), float16_t(1.0)));
    r0 = vec4(((-(f16vec4(r1.xyzw))) + f16vec4(r0.xyzw)));
    oC0 = vec4((f16vec4(r2.xxxx) * f16vec4(r0.xyzw) + f16vec4(r1.xyzw)));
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
