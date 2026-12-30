#version 450
// PS_4aec022400c8  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[8]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c8 = vec4(1.0, 0.0, 0.100000001, 0.5);
const vec4 _def_c9 = vec4(0.111111112, 10.0, 0.200000003, 0.833333313);
const vec4 _def_c10 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c11 = vec4(1.5, 0.0, 0.0, 0.0);
const vec4 _def_c12 = vec4(-1.0, 0.0, 1.0, 0.5);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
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
    r0.x = clamp(_in_l3.z, float(0.0), float(1.0));
    r1.x = max(_def_c8.z, r0.x);
    r0.x = ((-(r1.x)) + _def_c8.x);
    r0.y = float((float16_t(r1.x) + (-(float16_t(_def_c8.z)))));
    r0.z = ps_rcp(_in_l4.w);
    r0.w = (_in_l4.z * r0.z + (-(ps_c[6].x)));
    r1.xy = (r0.zz * _in_l4.xy);
    r0.x = (ps_c[6].y * (-(r0.x)) + r0.w);
    r2 = _def_c12.xyzw;
    r3 = (ps_c[5].wwww * r2.xyzy + r2.yzyz);
    r4.xy = (r1.xy * _def_c8.ww + _def_c8.ww);
    r4.w = (-(r4.y));
    r0.zw = (r3.xy + r4.xw);
    r1.zw = (r3.zw + r4.xw);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.zw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.y = r5.x;
    r2 = (ps_c[5].wwww * r2.yzyx + r2.wywy);
    r5.x = (r1.x * _def_c8.w);
    r5.y = (r1.y * (-(_def_c8.w)) + _def_c8.w);
    r0.zw = (r2.xy + r5.xy);
    r1.zw = (r2.zw + r5.xy);
    r2.xy = (r5.xy + _def_c8.wy);
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.zw);
    r3.z = r6.x;
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.w = r6.x;
    r3 = ((-(r0.xxxx)) + r3.xyzw);
    r3 = mix(_def_c8.yyyy, _def_c8.xxxx, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r0.z = dot(r3.xyzw, r3.xyzw);
    r4.z = ((-(r4.y)) + _def_c8.x);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xz);
    r0.w = ((-(r0.x)) + r3.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c8.x) : (_def_c8.y));
    r0.z = (r0.z + r0.w);
    r5.z = (r1.x * _def_c8.w + _def_c8.w);
    r1.xy = vec2((f16vec2(r1.xy) * f16vec2(r1.xy)));
    r1.zw = (r5.zy + ps_c[7].xx);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r1.zw = (r2.xy + (-(ps_c[7].xx)));
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy);
    r3.yz = r2.xx;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.w = r2.x;
    r2 = ((-(r0.xxxx)) + r3.xyzw);
    r2 = mix(_def_c8.yyyy, _def_c8.xxxx, vec4(greaterThanEqual(r2.xyzw, vec4(0.0))));
    r0.x = dot(r2.xyzw, r2.xyzw);
    r0.x = (r0.z + r0.x);
    r0.zw = vec2(clamp((f16vec2(r1.xy) * (-(f16vec2(r1.xy))) + f16vec2(_def_c8.xx)), f16vec2(0.0), f16vec2(1.0)));
    r0.z = float((float16_t(r0.z) * (-(float16_t(r0.w))) + float16_t(_def_c8.x)));
    r0.x = float((float16_t(r0.x) * float16_t(_def_c9.x) + float16_t(r0.z)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(_def_c9.y)), float16_t(0.0), float16_t(1.0)));
    r0.x = float(clamp((float16_t(r0.x) * float16_t(r0.y)), float16_t(0.0), float16_t(1.0)));
    r0.y = float((float16_t(_def_c9.z) + float16_t(_in_l3.z)));
    r0.z = float((float16_t(r0.y) * float16_t(_def_c9.w)));
    r0.y = float(clamp((float16_t(r0.y) * float16_t(_def_c10.x) + float16_t(_def_c10.y)), float16_t(0.0), float16_t(1.0)));
    r1.x = float(max(float16_t(r0.z), float16_t(_def_c8.y)));
    r0.x = float((float16_t(r0.x) * float16_t(r1.x)));
    r0.y = float((float16_t(r0.y) * float16_t(_def_c10.z) + float16_t(_def_c10.w)));
    r0.yzw = vec3((f16vec3(r0.yyy) * f16vec3(ps_c[4].xyz)));
    r1.xyz = vec3((f16vec3(ps_c[3].xyz) * f16vec3(r0.xxx) + f16vec3(r0.yzw)));
    r0.xyz = vec3((f16vec3(r0.yzw) * f16vec3(_def_c11.xxx) + f16vec3(r1.xyz)));
    r1.xyz = (_def_c8.xxy * _in_l3.xyx);
    r1.w = ps_c[1].x;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xy, r1.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    r0.w = float((float16_t(_def_c8.x) + (-(float16_t(_in_l3.w)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[2].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l3.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[0].xxx)));
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r2.xyz)));
    oC0.w = float(float16_t(_def_c8.x));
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
