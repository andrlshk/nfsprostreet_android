#version 450
// PS_293e58a605ab  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[11]; };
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
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c11 = vec4(-0.00100000005, 0.0, 1.0, 3.0999999);
const vec4 _def_c12 = vec4(0.333000004, 0.00999999978, 0.0, 0.0);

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
    f16vec4 r6 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.w = float((float16_t(_in_l7.w) + float16_t(_def_c11.x)));
    r0.x = float(((float16_t(r0.w) >= float16_t(0.0)) ? (float16_t(_def_c11.y)) : (float16_t(_def_c11.z))));
    r0.x = float((float16_t(r0.x) + float16_t(ps_c[10].x)));
    r1.xyz = (_in_l4.xyz * _def_c11.www);
    vec3 _nrm_s_4 = _in_l8.xyz;
    vec4 _nrm_v_4 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_4, _nrm_s_4));
    r2.xyz = _nrm_v_4.xyz;
    vec3 _nrm_s_5 = _in_l7.xyz;
    vec4 _nrm_v_5 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_5, _nrm_s_5));
    r3.xyz = _nrm_v_5.xyz;
    r1.w = dot((-(r3.xyz)), r2.xyz);
    r1.w = (r1.w + r1.w);
    r4.xyz = (r2.xyz * (-(r1.www)) + (-(r3.xyz)));
    r5.x = dot(r4.xyz, ps_c[0].xyz);
    r5.y = dot(r4.xyz, ps_c[1].xyz);
    r5.z = dot(r4.xyz, ps_c[2].xyz);
#if PS_VK_GUARD_VOL
    if ((-float(r0.x)) >= 0.0) {
#endif
        r1 = vec4(f16vec4(texture(sampler3D(g_tex3d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xyz)));
        r4 = vec4(f16vec4(texture(sampler3D(g_tex3d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l4.xyz)));
#if PS_VK_GUARD_VOL
    }
#endif
    r6 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w));
    r5 = texture(samplerCube(g_texcube[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r5.xyz);
    r0.yzw = vec3((f16vec3(r1.zyx) + f16vec3(r4.zyx)));
    r0.yzw = vec3((f16vec3(r0.yzw) + (-(f16vec3(_def_c11.zzz)))));
    r1.xyz = vec3((f16vec3(r0.wzy) * f16vec3(_in_l7.www) + f16vec3(r2.xyz)));
    r4.xyz = vec3(ps_nrm16(f16vec3(r1.xyz)));
    r0.xyz = vec3(mix(f16vec3(r2.xyz), f16vec3(r4.xyz), f16vec3(greaterThanEqual((-(f16vec3(r0.xxx))), f16vec3(0.0)))));
    r0.w = float(dot((-(f16vec3(r3.xyz))), f16vec3(r0.xyz)));
    r0.w = float((float16_t(r0.w) + float16_t(r0.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * (-(f16vec3(r0.www))) + (-(f16vec3(r3.xyz)))));
    r5.w = float(clamp(dot(f16vec3(r0.xyz), f16vec3(ps_c[4].xyz)), float16_t(0.0), float16_t(1.0)));
    r0.x = ps_pow(r5.w, ps_c[9].y);
    r1.xyz = vec3(f16vec3(ps_c[7].xyz));
    r0.yzw = vec3((f16vec3(r1.zyx) * f16vec3(r0.xxx) + f16vec3(ps_c[6].zyx)));
    r0.yzw = vec3((f16vec3(r0.yzw) * f16vec3(ps_c[5].zyx)));
    r5.w = float(min(float16_t(ps_c[8].y), r6.w));
    r5.w = float(((-(float16_t(r5.w))) + float16_t(_def_c11.z)));
    r5.w = float((float16_t(r0.x) * float16_t(r5.w)));
    r0.xyz = vec3((f16vec3(r0.wzy) * f16vec3(r5.www)));
    r0.w = float(dot(f16vec3(_in_l0.xyz), f16vec3(_def_c12.xxx)));
    r5.w = float(((-(r6.w)) + float16_t(_def_c11.z)));
    r5.w = float((float16_t(r5.w) * float16_t(ps_c[8].x)));
    r1.xyz = vec3(mix(f16vec3(r0.www), f16vec3(_in_l0.xyz), f16vec3(r5.www)));
    r1.xyz = vec3((r6.xyz * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r1.xyz)));
    r1.xyz = vec3(((-(f16vec3(r5.xyz))) + f16vec3(ps_c[3].xxx)));
    r2.xyz = vec3(max(f16vec3(_def_c12.yyy), f16vec3(r1.xyz)));
    r1.x = ps_rcp(r2.x);
    r1.y = ps_rcp(r2.y);
    r1.z = ps_rcp(r2.z);
    r1.xyz = vec3((f16vec3(r5.xyz) * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l1.xyz)));
    r0.w = float(min(float16_t(ps_c[8].z), r6.w));
    r0.w = float(((-(float16_t(r0.w))) + float16_t(_def_c11.z)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(r0.www)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r0.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[3].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    r6.xyz = (f16vec3(r0.xyz) * f16vec3(r2.xyz));
    oC0 = vec4(r6.xyzw);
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
