#version 450
// PS_c8ae06cbfdde  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif
#ifndef PS_VK_GUARD_VOL
#define PS_VK_GUARD_VOL 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[12]; };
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

const vec4 _def_c12 = vec4(-0.00100000005, 0.0, 1.0, 3.0999999);
const vec4 _def_c13 = vec4(4.0, 0.00999999978, 0.0, 0.0);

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
    f16vec4 r3 = f16vec4(0.0);
    f16vec4 r4 = f16vec4(0.0);
    vec4 r5 = vec4(0.0);
    f16vec4 r6 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.x = (_def_c12.x + _in_l7.w);
    r0.x = ((r0.x >= float(0.0)) ? (_def_c12.y) : (_def_c12.z));
    r0.x = (r0.x + ps_c[3].x);
    r0.yzw = (_def_c12.www * _in_l4.xyz);
#if PS_VK_GUARD_VOL
    if ((-float(r0.x)) >= 0.0) {
#endif
        r1 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r0.yzw);
        r2 = texture(sampler3D(g_tex3d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l4.xyz);
#if PS_VK_GUARD_VOL
    }
#endif
    r0.yzw = (r1.xyz + r2.xyz);
    r0.yzw = (r0.yzw + (-(_def_c12.zzz)));
    vec3 _nrm_s_8 = _in_l8.xyz;
    vec4 _nrm_v_8 = _in_l8.xyzw * ps_rsq(dot(_nrm_s_8, _nrm_s_8));
    r1.xyz = _nrm_v_8.xyz;
    r0.yzw = (r0.yzw * _in_l7.www + r1.xyz);
    vec3 _nrm_s_10 = r0.yzw;
    vec4 _nrm_v_10 = r0.yzww * ps_rsq(dot(_nrm_s_10, _nrm_s_10));
    r2.xyz = _nrm_v_10.xyz;
    r0.xyz = mix(r1.xyz, r2.xyz, vec3(greaterThanEqual((-(r0.xxx)), vec3(0.0))));
    vec3 _nrm_s_12 = _in_l7.xyz;
    vec4 _nrm_v_12 = _in_l7.xyzw * ps_rsq(dot(_nrm_s_12, _nrm_s_12));
    r2.xyz = _nrm_v_12.xyz;
    r0.w = dot((-(r2.xyz)), r0.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r0.xyz * (-(r0.www)) + (-(r2.xyz)));
    r0.x = clamp(dot(r0.xyz, ps_c[6].xyz), float(0.0), float(1.0));
    r1.w = ps_pow(r0.x, ps_c[11].y);
    r0.xyz = vec3(f16vec3(ps_c[9].xyz));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.www) + f16vec3(ps_c[8].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(ps_c[7].xyz)));
    r3 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy, _in_l3.w));
    r0.w = float(max(r3.w, float16_t(_def_c12.y)));
    r4.xy = min(f16vec2(ps_c[10].yz), f16vec2(r0.ww));
    r4.xy = ((-(r4.xy)) + f16vec2(_def_c12.zz));
    r0.w = float(min(float16_t(ps_c[10].w), r3.w));
    r0.w = float(((-(float16_t(r0.w))) + float16_t(_def_c12.z)));
    r4.xy = (r4.yx * f16vec2(r0.ww));
    r0.w = float((float16_t(r1.w) * r4.y));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r0.www)));
    r5 = vec4((f16vec4(_in_l0.xyzw) * r3.xyzw + (-(f16vec4(_in_l0.xyzw)))));
    r0.w = float(clamp((r3.w * float16_t(_def_c13.x)), float16_t(0.0), float16_t(1.0)));
    r3 = (f16vec4(ps_c[10].wwww) * f16vec4(r5.xyzw) + f16vec4(_in_l0.xyzw));
    r5.xyz = vec3(f16vec3(_in_l0.xyz));
    r4.yzw = mix(f16vec3(_in_l1.www), f16vec3(r5.xyz), f16vec3(ps_c[10].xxx));
    r5.xzw = _in_l3.xzw;
    r5.y = _in_l9.x;
    r5 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r5.xy, r5.w)));
    r6.xyz = (r4.yzw * f16vec3(r5.xyz));
    r6.w = (float16_t(r0.w) * float16_t(r5.w));
    r0.w = float(min(float16_t(ps_c[4].x), float16_t(r5.w)));
    r5 = vec4(mix(r3.xyzw, r6.xyzw, f16vec4(r0.wwww)));
    r3.xyz = (f16vec3(r5.xyz) * f16vec3(_in_l3.zzz));
    oC0.w = float(float16_t(r5.w));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.zzz) + r3.xyz));
    r0.w = dot((-(r2.xyz)), r1.xyz);
    r0.w = (r0.w + r0.w);
    r1.xyz = (r1.xyz * (-(r0.www)) + (-(r2.xyz)));
    r2.x = dot(r1.xyz, ps_c[0].xyz);
    r2.y = dot(r1.xyz, ps_c[1].xyz);
    r2.z = dot(r1.xyz, ps_c[2].xyz);
    r1 = texture(samplerCube(g_texcube[pc.tex_idx[0].w], g_samp[pc.samp_idx[0].w]), r2.xyz);
    r2.xyz = vec3(((-(f16vec3(r1.xyz))) + f16vec3(ps_c[5].xxx)));
    r3.xyz = max(f16vec3(_def_c13.yyy), f16vec3(r2.xyz));
    r2.x = ps_rcp(float(r3.x));
    r2.y = ps_rcp(float(r3.y));
    r2.z = ps_rcp(float(r3.z));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(r2.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l1.xyz)));
    r1.xyz = vec3((r4.xxx * f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l8.www)));
    r0.xyz = vec3((f16vec3(r1.xyz) * f16vec3(_in_l3.zzz) + f16vec3(r0.xyz)));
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
