#version 450
// PS_07b4a26449e3  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[22]; };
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

const vec4 _def_c22 = vec4(-0.00100000005, 3.0999999, 1.5, 0.100000001);
const vec4 _def_c23 = vec4(2.0, -1.0, 1.0, 0.0);
const vec4 _def_c24 = vec4(0.5, 0.0, 1.0, -1.0);
const vec4 _def_c25 = vec4(0.111111112, 10.0, 9.99999975e-05, 0.00999999978);
const vec4 _def_c26 = vec4(7.0, 0.0, 0.0, 0.0);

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
    vec4 r8 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy, _in_l3.w);
    r0.zw = (r0.xy * _def_c23.xx + _def_c23.yy);
    r1.xy = (r0.xy + r0.xy);
    r0.x = (dot(r0.zw, (-(r0.zw))) + _def_c23.z);
    r0.x = ps_rsq(r0.x);
    r1.z = ps_rcp(r0.x);
    r0.xyz = (r1.xyz + _def_c23.yyy);
    r0.w = _in_l4.w;
    r0.w = (r0.w * _in_l0.w);
    r0.xyz = (r0.www * r0.xyz + _def_c23.wwz);
    r1.x = min(ps_c[10].x, r0.w);
    vec3 _nrm_s_11 = r0.xyz;
    vec4 _nrm_v_11 = r0.xyzw * ps_rsq(dot(_nrm_s_11, _nrm_s_11));
    r2.xyz = _nrm_v_11.xyz;
    vec3 _nrm_s_12 = _in_l8.xyz;
    vec4 _nrm_v_12 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_12, _nrm_s_12));
    r0.xyz = _nrm_v_12.xyz;
    vec3 _nrm_s_13 = _in_l9.xyz;
    vec4 _nrm_v_13 = _in_l9.xyzw * ps_rsq(dot(_nrm_s_13, _nrm_s_13));
    r3.xyz = _nrm_v_13.xyz;
    r1.yzw = (r0.zxy * r3.yzx);
    r1.yzw = (r0.yzx * r3.zxy + (-(r1.yzw)));
    r1.yzw = (r2.yyy * r1.yzw);
    r1.yzw = (r2.xxx * r3.xyz + r1.yzw);
    r0.xyz = (r2.zzz * r0.xyz + r1.yzw);
    r0.w = clamp(dot(ps_c[3].xyz, r0.xyz), float(0.0), float(1.0));
    r1.y = clamp(r0.w, float(0.0), float(1.0));
    r2.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[6].xyz)));
    r0.w = max(_def_c22.w, r1.y);
    r1.y = ((-(r0.w)) + _def_c23.z);
    r0.w = (r0.w + (-(_def_c22.w)));
    r1.z = ps_rcp(_in_l5.w);
    r1.w = (_in_l5.z * r1.z + (-(ps_c[17].x)));
    r1.y = (ps_c[17].y * (-(r1.y)) + r1.w);
    r3 = _def_c24.xyzw;
    r3 = (ps_c[16].wwww * r3.yzyw + r3.xyxy);
    r4.xy = (_def_c24.xx * _in_l5.xy);
    r5.x = (r1.z * r4.x);
    r5.y = (r4.y * (-(r1.z)) + _def_c24.x);
    r3 = (r3.xyzw + r5.xyxy);
    r4.zw = (r5.xy + _def_c24.xy);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r3.xy);
    r6.z = r6.x;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r3.zw);
    r6.w = r3.x;
    r3.yzw = _def_c23.yzw;
    r3 = (ps_c[16].wwww * r3.ywzw + r3.wzwz);
    r7.xy = (r4.xy * r1.zz + _def_c24.xx);
    r5.z = (r4.x * r1.z + _def_c24.x);
    r7.w = (-(r7.y));
    r1.zw = (r3.xy + r7.xw);
    r3.xy = (r3.zw + r7.xw);
    r8 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r1.zw);
    r6.x = r8.x;
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r3.xy);
    r6.y = r3.x;
    r3 = ((-(r1.yyyy)) + r6.xyzw);
    r3 = mix(_def_c23.wwww, _def_c23.zzzz, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r1.z = dot(r3.xyzw, r3.xyzw);
    r7.z = ((-(r7.y)) + _def_c23.z);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r7.xz);
    r1.w = ((-(r1.y)) + r3.x);
    r1.w = ((r1.w >= float(0.0)) ? (_def_c23.z) : (_def_c23.w));
    r1.z = (r1.z + r1.w);
    r3.xy = (r5.zy + ps_c[11].xx);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r3.xy);
    r4.xy = (r4.zw + (-(ps_c[11].xx)));
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r4.zw);
    r3.yz = r5.xx;
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[1].z], g_samp[pc.samp_idx[1].z]), r4.xy);
    r3.w = r4.x;
    r3 = ((-(r1.yyyy)) + r3.xyzw);
    r3 = mix(_def_c23.wwww, _def_c23.zzzz, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r1.y = dot(r3.xyzw, r3.xyzw);
    r1.y = (r1.z + r1.y);
    r1.y = (r1.y * _def_c25.x);
    r0.w = clamp((r0.w * _def_c25.y), float(0.0), float(1.0));
    r0.w = clamp((r1.y * r0.w), float(0.0), float(1.0));
    r0.w = clamp((r0.w + _def_c24.x), float(0.0), float(1.0));
    r1.y = float(clamp(dot(f16vec3(ps_c[4].xyz), f16vec3(r0.xyz)), float16_t(0.0), float16_t(1.0)));
    r1.yzw = vec3((f16vec3(r1.yyy) * f16vec3(ps_c[7].xyz)));
    r1.yzw = vec3((f16vec3(r2.xyz) * f16vec3(r0.www) + f16vec3(r1.yzw)));
    r0.w = (r0.w + (-(_def_c24.x)));
    r2.x = float(clamp(dot(f16vec3(ps_c[5].xyz), f16vec3(r0.xyz)), float16_t(0.0), float16_t(1.0)));
    r1.yzw = vec3((f16vec3(ps_c[8].xyz) * f16vec3(r2.xxx) + f16vec3(r1.yzw)));
    vec3 _nrm_s_79 = _in_l7.xyz;
    vec4 _nrm_v_79 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_79, _nrm_s_79));
    r2.xyz = _nrm_v_79.xyz;
    r2.w = float(clamp(dot(f16vec3(r2.xyz), f16vec3(r0.xyz)), float16_t(0.0), float16_t(1.0)));
    r2.w = (r2.w + _def_c25.z);
    r3.x = ps_pow(r2.w, ps_c[18].x);
    r2.w = float(min(float16_t(ps_c[19].x), float16_t(r3.x)));
    r2.w = float((float16_t(r2.w) * float16_t(ps_c[19].z)));
    r3.xyz = vec3(f16vec3(ps_c[21].xyz));
    r3.xyz = vec3((f16vec3(r2.www) * f16vec3(r3.xyz) + f16vec3(ps_c[20].xyz)));
    r4.xyz = vec3((f16vec3(r1.yzw) * f16vec3(r3.xyz) + (-(f16vec3(_in_l1.www)))));
    r3.xyz = vec3((f16vec3(r1.yzw) * f16vec3(r3.xyz)));
    r4.xyz = vec3((f16vec3(ps_c[15].xxx) * f16vec3(r4.xyz) + f16vec3(_in_l1.www)));
    r4.xyz = vec3((f16vec3(r1.yzw) * f16vec3(r4.xyz)));
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w);
    r5.xyz = vec3((f16vec3(r5.xyz) * f16vec3(r3.xyz) + (-(f16vec3(r3.xyz)))));
    r3.xyz = vec3((f16vec3(ps_c[15].xxx) * f16vec3(r5.xyz) + f16vec3(r3.xyz)));
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[1].y], g_samp[pc.samp_idx[1].y]), _in_l3.xy, _in_l3.w);
    r4.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r6.xyz) + (-(f16vec3(r3.xyz)))));
    r2.w = min(ps_c[10].x, r6.w);
    r3.xyz = vec3((f16vec3(r2.www) * f16vec3(r4.xyz) + f16vec3(r3.xyz)));
    r2.w = clamp(((-(r2.w)) + _def_c22.z), float(0.0), float(1.0));
    r4 = texture(sampler2D(g_tex2d[pc.tex_idx[1].x], g_samp[pc.samp_idx[1].x]), _in_l3.xy, _in_l3.w);
    r1.yzw = vec3((f16vec3(r1.yzw) * f16vec3(r4.xyz)));
    r1.x = float((float16_t(r4.w) * (-(float16_t(r1.x))) + float16_t(_def_c23.z)));
    r1.yzw = vec3((f16vec3(r1.yzw) + f16vec3(r1.yzw)));
    r4.xyz = (_def_c22.yyy * _in_l4.xyz);
#if PS_VK_GUARD_VOL
    if ((_in_l7.w + _def_c22.x) >= 0.0) {
#endif
        r4 = vec4(f16vec4(texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r4.xyz)));
        r6 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l4.xyz);
#if PS_VK_GUARD_VOL
    }
#endif
    r4.xyz = vec3((f16vec3(r4.xyz) + f16vec3(r6.xyz)));
    r4.xyz = vec3((f16vec3(r4.xyz) + f16vec3(_def_c23.yyy)));
    r4.xyz = vec3((f16vec3(r4.xyz) * f16vec3(_in_l7.www) + f16vec3(r0.xyz)));
    r5.xyz = vec3(ps_nrm16(f16vec3(r4.xyz)));
    r3.w = float((float16_t(_def_c22.x) + float16_t(_in_l7.w)));
    r3.w = float(((float16_t(r3.w) >= float16_t(0.0)) ? (float16_t(_def_c23.w)) : (float16_t(_def_c23.z))));
    r3.w = float((float16_t(r3.w) + float16_t(ps_c[9].x)));
    r4.xyz = vec3(mix(f16vec3(r0.xyz), f16vec3(r5.xyz), f16vec3(greaterThanEqual((-(f16vec3(r3.www))), f16vec3(0.0)))));
    r3.w = float(dot((-(f16vec3(r2.xyz))), f16vec3(r4.xyz)));
    r3.w = float((float16_t(r3.w) + float16_t(r3.w)));
    r4.xyz = vec3((f16vec3(r4.xyz) * (-(f16vec3(r3.www))) + (-(f16vec3(r2.xyz)))));
    r3.w = float(clamp(dot(f16vec3(r4.xyz), f16vec3(ps_c[3].xyz)), float16_t(0.0), float16_t(1.0)));
    r4.x = ps_pow(r3.w, ps_c[18].y);
    r5.xyz = vec3(f16vec3(ps_c[14].xyz));
    r4.yzw = vec3((f16vec3(r5.xyz) * f16vec3(r4.xxx) + f16vec3(ps_c[13].xyz)));
    r4.yzw = vec3((f16vec3(r4.yzw) * f16vec3(ps_c[6].xyz)));
    r6.xy = min(ps_c[15].yz, r5.ww);
    oC0.w = float(float16_t(r5.w));
    r5.xy = ((-(r6.xy)) + _def_c23.zz);
    r3.w = float((float16_t(r4.x) * float16_t(r5.x)));
    r2.w = (r2.w * r5.y);
    r4.xyz = vec3((f16vec3(r4.yzw) * f16vec3(r3.www)));
    r3.w = float(((-(float16_t(r1.x))) + float16_t(_def_c23.z)));
    r5.xyz = vec3((f16vec3(r4.xyz) * f16vec3(r3.www)));
    r4.xyz = vec3((f16vec3(r1.xxx) * f16vec3(r4.xyz)));
    r1.yzw = vec3((f16vec3(r5.xyz) * f16vec3(_def_c26.xxx) + f16vec3(r1.yzw)));
    r5.xyz = vec3(mix(f16vec3(r1.yzw), f16vec3(r3.xyz), f16vec3(r1.xxx)));
    r1.yzw = vec3((f16vec3(r5.xyz) * f16vec3(_in_l3.zzz)));
    r0.w = (r0.w + r0.w);
    r3.xyz = vec3((f16vec3(r4.xyz) * f16vec3(_in_l3.zzz)));
    r1.yzw = vec3((f16vec3(r3.xyz) * f16vec3(r0.www) + f16vec3(r1.yzw)));
    r0.w = dot((-(r2.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r2.xyz)));
    r2.x = dot(r0.xyz, ps_c[0].xyz);
    r2.y = dot(r0.xyz, ps_c[1].xyz);
    r2.z = dot(r0.xyz, ps_c[2].xyz);
    r0 = texture(samplerCube(g_texcube[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xyz);
    r2.xyz = vec3(((-(f16vec3(r0.xyz))) + f16vec3(ps_c[12].xxx)));
    r3.xyz = vec3(max(f16vec3(_def_c25.www), f16vec3(r2.xyz)));
    r2.x = ps_rcp(r3.x);
    r2.y = ps_rcp(r3.y);
    r2.z = ps_rcp(r3.z);
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l1.xyz)));
    r0.xyz = vec3((f16vec3(r2.www) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r1.xxx) * f16vec3(r0.xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r1.yzw)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[12].xxx)));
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
