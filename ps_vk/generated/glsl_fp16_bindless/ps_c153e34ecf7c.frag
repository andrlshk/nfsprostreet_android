#version 450
// PS_c153e34ecf7c  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[15]; };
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

const vec4 _def_c15 = vec4(-0.00100000005, 0.0, 1.0, 3.0999999);
const vec4 _def_c16 = vec4(4.0, 0.00999999978, 0.100000001, 0.5);
const vec4 _def_c17 = vec4(0.200000003, 10.0, 0.0, 0.0);
const vec4 _def_c18 = vec4(0.0, 0.5, -1.0, 1.0);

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
    r0 = _def_c18.xyzw;
    r1 = (ps_c[11].wwww * r0.zxwx + r0.xwxw);
    r2.xy = (_def_c16.ww * _in_l5.xy);
    r2.z = ps_rcp(_in_l5.w);
    r3.w = (r2.x * r2.z + _def_c16.w);
    r3.z = (r2.y * (-(r2.z)) + (-(_def_c16.w)));
    r1.xy = (r1.xy + r3.wz);
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r1.xy);
    r3.xy = (r2.xy * r2.zz);
    r2.xy = (r2.xy * r2.zz + _def_c16.ww);
    r1.x = (_in_l5.z * r2.z + (-(ps_c[12].x)));
    r5 = (r3.xzxz + _def_c18.xyyx);
    r3.xy = (r3.xy * _def_c18.wz + _def_c18.xy);
    r1.yz = (r1.zw + r5.zw);
    r3.zw = (r5.xy + r5.xy);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r1.yz);
    r4.y = r5.x;
    r0 = (ps_c[11].wwww * r0.xwxz + r0.yxyx);
    r0 = (r3.xyxy + r0.xyzw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r0.xy);
    r4.z = r5.x;
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r0.zw);
    r4.w = r0.x;
    vec3 _nrm_s_23 = _in_l8.xyz;
    vec4 _nrm_v_23 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_23, _nrm_s_23));
    r0.xyz = _nrm_v_23.xyz;
    r0.w = clamp(dot(ps_c[6].xyz, r0.xyz), float(0.0), float(1.0));
    r1.y = max(_def_c16.z, r0.w);
    r0.w = ((-(r1.y)) + _def_c15.z);
    r1.y = float((float16_t(r1.y) + (-(float16_t(_def_c16.z)))));
    r0.w = (ps_c[12].y * (-(r0.w)) + r1.x);
    r4 = (r4.xyzw + (-(r0.wwww)));
    r4 = mix(_def_c15.yyyy, _def_c15.zzzz, vec4(greaterThanEqual(r4.xyzw, vec4(0.0))));
    r1.x = dot(r4.xyzw, r4.xyzw);
    r2.w = ((-(r2.y)) + _def_c15.z);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), r2.xw);
    r0.w = ((-(r0.w)) + r2.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c15.z) : (_def_c15.y));
    r0.w = (r1.x + r0.w);
    r0.w = float((float16_t(r0.w) * float16_t(_def_c17.x)));
    r1.xz = vec2((f16vec2(r3.zw) * f16vec2(r3.zw)));
    r1.xz = vec2(clamp((f16vec2(r1.xz) * (-(f16vec2(r1.xz))) + f16vec2(_def_c15.zz)), f16vec2(0.0), f16vec2(1.0)));
    r0.w = float((float16_t(r1.x) * float16_t(r1.z) + (-(float16_t(r0.w)))));
    r0.w = float(((-(float16_t(r0.w))) + float16_t(_def_c15.z)));
    r1.x = float(clamp((float16_t(r1.y) * float16_t(_def_c17.y)), float16_t(0.0), float16_t(1.0)));
    r0.w = float((float16_t(r1.x) * float16_t(r0.w) + (-(float16_t(ps_c[13].x)))));
    r0.w = float(clamp((float16_t(r0.w) + float16_t(_def_c15.z)), float16_t(0.0), float16_t(1.0)));
    r0.w = float(clamp((float16_t(r0.w) + float16_t(_def_c16.w)), float16_t(0.0), float16_t(1.0)));
    r1.xyz = _in_l0.xyz;
    r2.xyz = mix(_in_l1.www, r1.xyz, ps_c[10].xxx);
    r1.xzw = _in_l3.xzw;
    r1.y = _in_l9.x;
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xy, r1.w);
    r2.xyz = (r2.xyz * r1.xyz);
    r3.x = float(min(float16_t(ps_c[4].x), float16_t(r1.w)));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r1.x = clamp((r4.w * _def_c16.x), float(0.0), float(1.0));
    r2.w = (r1.w * r1.x);
    r1 = vec4((f16vec4(_in_l0.xyzw) * f16vec4(r4.xyzw) + (-(f16vec4(_in_l0.xyzw)))));
    r1 = vec4((f16vec4(ps_c[10].wwww) * f16vec4(r1.xyzw) + f16vec4(_in_l0.xyzw)));
    r5 = vec4(mix(f16vec4(r1.xyzw), f16vec4(r2.xyzw), f16vec4(r3.xxxx)));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(r5.xyz)));
    oC0.w = float(float16_t(r5.w));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz)));
    r0.w = max(r4.w, _def_c15.y);
    r1.w = min(ps_c[10].w, r4.w);
    r2.xy = min(ps_c[10].yz, r0.ww);
    r2.xy = ((-(r2.xy)) + _def_c15.zz);
    r0.w = ((-(r1.w)) + _def_c15.z);
    r2.xy = (r2.yx * r0.ww);
    r0.w = (_def_c15.x + _in_l7.w);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c15.y) : (_def_c15.z));
    r0.w = (r0.w + ps_c[3].x);
    r3.xyz = (_def_c15.www * _in_l4.xyz);
#if PS_VK_GUARD_VOL
    if ((-float(r0.w)) >= 0.0) {
#endif
        r3 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r3.xyz);
        r4 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l4.xyz);
#if PS_VK_GUARD_VOL
    }
#endif
    r3.xyz = (r3.xyz + r4.xyz);
    r3.xyz = (r3.xyz + (-(_def_c15.zzz)));
    r3.xyz = (r3.xyz * _in_l7.www + r0.xyz);
    vec3 _nrm_s_77 = r3.xyz;
    vec4 _nrm_v_77 = r3.xyzw * ps_rsq(dot(_nrm_s_77, _nrm_s_77));
    r4.xyz = _nrm_v_77.xyz;
    r3.xyz = mix(r0.xyz, r4.xyz, vec3(greaterThanEqual((-(r0.www)), vec3(0.0))));
    vec3 _nrm_s_79 = _in_l7.xyz;
    vec4 _nrm_v_79 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_79, _nrm_s_79));
    r4.xyz = _nrm_v_79.xyz;
    r0.w = dot((-(r4.xyz)), r3.xyz);
    r0.w = (r0.w + r0.w);
    r3.xyz = (r3.xyz * (-(r0.www)) + (-(r4.xyz)));
    r0.w = clamp(dot(r3.xyz, ps_c[6].xyz), float(0.0), float(1.0));
    r1.w = ps_pow(r0.w, ps_c[14].y);
    r0.w = (r2.y * r1.w);
    r3.xyz = vec3(f16vec3(ps_c[9].xyz));
    r2.yzw = vec3((f16vec3(r3.xyz) * f16vec3(r1.www) + f16vec3(ps_c[8].xyz)));
    r2.yzw = vec3((f16vec3(r2.yzw) * f16vec3(ps_c[7].xyz)));
    r2.yzw = vec3((f16vec3(r0.www) * f16vec3(r2.yzw)));
    r1.xyz = vec3((f16vec3(r2.yzw) * f16vec3(_in_l3.zzz) + f16vec3(r1.xyz)));
    r0.w = dot((-(r4.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r4.xyz)));
    r2.y = dot(r0.xyz, ps_c[0].xyz);
    r2.z = dot(r0.xyz, ps_c[1].xyz);
    r2.w = dot(r0.xyz, ps_c[2].xyz);
    r0 = texture(samplerCube(g_texcube[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.yzw);
    r2.yzw = vec3(((-(f16vec3(r0.xyz))) + f16vec3(ps_c[5].xxx)));
    r3.xyz = vec3(max(f16vec3(_def_c16.yyy), f16vec3(r2.yzw)));
    r2.y = ps_rcp(r3.x);
    r2.z = ps_rcp(r3.y);
    r2.w = ps_rcp(r3.z);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.yzw)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l1.xyz)));
    r0.xyz = vec3((f16vec3(r2.xxx) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[5].xxx)));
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
