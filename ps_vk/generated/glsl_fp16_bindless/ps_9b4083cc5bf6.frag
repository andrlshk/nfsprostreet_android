#version 450
// PS_9b4083cc5bf6  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[14]; };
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
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c14 = vec4(-0.00100000005, 0.0, 1.0, 3.0999999);
const vec4 _def_c15 = vec4(0.333000004, 0.00999999978, 0.100000001, 0.5);
const vec4 _def_c16 = vec4(0.200000003, 10.0, 0.0, 0.0);
const vec4 _def_c17 = vec4(0.0, 0.5, -1.0, 1.0);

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
    vec4 oC0 = vec4(0.0);
    r0 = _def_c17.xyzw;
    r1 = (ps_c[9].wwww * r0.zxwx + r0.xwxw);
    r2.xy = (_def_c15.ww * _in_l5.xy);
    r2.z = ps_rcp(_in_l5.w);
    r3.w = (r2.x * r2.z + _def_c15.w);
    r3.z = (r2.y * (-(r2.z)) + (-(_def_c15.w)));
    r1.xy = (r1.xy + r3.wz);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.xy);
    r3.xy = (r2.xy * r2.zz);
    r2.xy = (r2.xy * r2.zz + _def_c15.ww);
    r1.x = (_in_l5.z * r2.z + (-(ps_c[10].x)));
    r5 = (r3.xzxz + _def_c17.xyyx);
    r3.xy = (r3.xy * _def_c17.wz + _def_c17.xy);
    r1.yz = (r1.zw + r5.zw);
    r3.zw = (r5.xy + r5.xy);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r1.yz);
    r4.y = r5.x;
    r0 = (ps_c[9].wwww * r0.xwxz + r0.yxyx);
    r0 = (r3.xyxy + r0.xyzw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r0.xy);
    r4.z = r5.x;
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r0.zw);
    r4.w = r0.x;
    vec3 _nrm_s_23 = _in_l8.xyz;
    vec4 _nrm_v_23 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_23, _nrm_s_23));
    r0.xyz = _nrm_v_23.xyz;
    r0.w = clamp(dot(ps_c[4].xyz, r0.xyz), float(0.0), float(1.0));
    r1.y = max(_def_c15.z, r0.w);
    r0.w = ((-(r1.y)) + _def_c14.z);
    r1.y = (r1.y + (-(_def_c15.z)));
    r0.w = (ps_c[10].y * (-(r0.w)) + r1.x);
    r4 = (r4.xyzw + (-(r0.wwww)));
    r4 = mix(_def_c14.yyyy, _def_c14.zzzz, vec4(greaterThanEqual(r4.xyzw, vec4(0.0))));
    r1.x = dot(r4.xyzw, r4.xyzw);
    r2.w = ((-(r2.y)) + _def_c14.z);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xw);
    r0.w = ((-(r0.w)) + r2.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c14.z) : (_def_c14.y));
    r0.w = (r1.x + r0.w);
    r0.w = (r0.w * _def_c16.x);
    r1.xz = (r3.zw * r3.zw);
    r1.xz = clamp((r1.xz * (-(r1.xz)) + _def_c14.zz), vec2(0.0), vec2(1.0));
    r0.w = (r1.x * r1.z + (-(r0.w)));
    r0.w = ((-(r0.w)) + _def_c14.z);
    r1.x = clamp((r1.y * _def_c16.y), float(0.0), float(1.0));
    r0.w = (r1.x * r0.w + (-(ps_c[11].x)));
    r0.w = clamp((r0.w + _def_c14.z), float(0.0), float(1.0));
    r1.x = float(clamp((float16_t(r0.w) + float16_t(_def_c15.w)), float16_t(0.0), float16_t(1.0)));
    r1.y = float(dot(f16vec3(_in_l0.xyz), f16vec3(_def_c15.xxx)));
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r1.z = float(((-(float16_t(r2.w))) + float16_t(_def_c14.z)));
    r1.z = float((float16_t(r1.z) * float16_t(ps_c[8].x)));
    r3.xyz = vec3(mix(f16vec3(r1.yyy), f16vec3(_in_l0.xyz), f16vec3(r1.zzz)));
    r1.yzw = vec3((f16vec3(r2.xyz) * f16vec3(r3.xyz)));
    r1.xyz = vec3((f16vec3(r1.xxx) * f16vec3(r1.yzw)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz)));
    r1.w = float((float16_t(_def_c14.x) + float16_t(_in_l7.w)));
    r1.w = float(((float16_t(r1.w) >= float16_t(0.0)) ? (float16_t(_def_c14.y)) : (float16_t(_def_c14.z))));
    r1.w = float((float16_t(r1.w) + float16_t(ps_c[13].x)));
    r2.xyz = (_def_c14.www * _in_l4.xyz);
#if PS_VK_GUARD_VOL
    if ((-float(r1.w)) >= 0.0) {
#endif
        r3 = texture(sampler3D(g_tex3d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r2.xyz);
        r4 = vec4(f16vec4(texture(sampler3D(g_tex3d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l4.xyz)));
#if PS_VK_GUARD_VOL
    }
#endif
    r2.xyz = vec3((f16vec3(r3.xyz) + f16vec3(r4.xyz)));
    r2.xyz = vec3((f16vec3(r2.xyz) + (-(f16vec3(_def_c14.zzz)))));
    r2.xyz = vec3((f16vec3(r2.xyz) * f16vec3(_in_l7.www) + f16vec3(r0.xyz)));
    r3.xyz = vec3(ps_nrm16(f16vec3(r2.xyz)));
    r2.xyz = vec3(mix(f16vec3(r0.xyz), f16vec3(r3.xyz), f16vec3(greaterThanEqual((-(f16vec3(r1.www))), f16vec3(0.0)))));
    vec3 _nrm_s_65 = _in_l7.xyz;
    vec4 _nrm_v_65 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_65, _nrm_s_65));
    r3.xyz = _nrm_v_65.xyz;
    r1.w = float(dot((-(f16vec3(r3.xyz))), f16vec3(r2.xyz)));
    r1.w = float((float16_t(r1.w) + float16_t(r1.w)));
    r2.xyz = vec3((f16vec3(r2.xyz) * (-(f16vec3(r1.www))) + (-(f16vec3(r3.xyz)))));
    r1.w = float(clamp(dot(f16vec3(r2.xyz), f16vec3(ps_c[4].xyz)), float16_t(0.0), float16_t(1.0)));
    r2.x = ps_pow(r1.w, ps_c[12].y);
    r4.xyz = vec3(f16vec3(ps_c[7].xyz));
    r4.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r2.xxx) + f16vec3(ps_c[6].xyz)));
    r4.xyz = vec3((f16vec3(r4.xyz) * f16vec3(ps_c[5].xyz)));
    r5.xy = min(ps_c[8].yz, r2.ww);
    oC0.w = float(float16_t(r2.w));
    r2.yz = ((-(r5.xy)) + _def_c14.zz);
    r1.w = float((float16_t(r2.x) * float16_t(r2.y)));
    r2.xyw = vec3((f16vec3(r4.xyz) * f16vec3(r1.www)));
    r2.xyw = vec3((f16vec3(r2.xyw) * f16vec3(_in_l3.zzz)));
    r1.xyz = vec3((f16vec3(r2.xyw) * f16vec3(r0.www) + f16vec3(r1.xyz)));
    r0.w = dot((-(r3.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r3.xyz)));
    r2.x = dot(r0.xyz, ps_c[0].xyz);
    r2.y = dot(r0.xyz, ps_c[1].xyz);
    r2.w = dot(r0.xyz, ps_c[2].xyz);
    r0 = texture(samplerCube(g_texcube[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xyw);
    r2.xyw = vec3(((-(f16vec3(r0.xyz))) + f16vec3(ps_c[3].xxx)));
    r3.xyz = vec3(max(f16vec3(_def_c15.yyy), f16vec3(r2.xyw)));
    r2.x = ps_rcp(r3.x);
    r2.y = ps_rcp(r3.y);
    r2.w = ps_rcp(r3.z);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyw)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l1.xyz)));
    r0.xyz = vec3((f16vec3(r2.zzz) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r1.xyz)));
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
