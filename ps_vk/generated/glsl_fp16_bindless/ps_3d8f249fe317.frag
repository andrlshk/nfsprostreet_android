#version 450
// PS_3d8f249fe317  profile=ps_3_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[4]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c4 = vec4(1.0, 0.0, 0.100000001, 0.5);
const vec4 _def_c5 = vec4(0.600000024, 0.300000012, 0.0, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.x = clamp(_in_l3.z, float(0.0), float(1.0));
    r1.x = max(_def_c4.z, r0.x);
    r0.x = ((-(r1.x)) + _def_c4.x);
    r0.y = ps_rcp(_in_l6.w);
    r0.z = (_in_l6.z * r0.y + (-(ps_c[3].x)));
    r0.x = (ps_c[3].y * (-(r0.x)) + r0.z);
    r0.zw = (_def_c4.ww * _in_l6.xy);
    r0.yz = (r0.zw * r0.yy + _def_c4.ww);
    r0.w = ((-(r0.z)) + _def_c4.x);
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.yw);
    r0.x = ((-(r0.x)) + r1.x);
    r0.x = ((r0.x >= float(0.0)) ? (_def_c4.x) : (_def_c4.y));
    r0.x = (r0.x + _in_l5.w);
    r0.x = float((float16_t(r0.x) * float16_t(_in_l3.z)));
    r0.x = float((float16_t(r0.x) * float16_t(_def_c5.x) + float16_t(_def_c5.y)));
    r1.xyz = vec3(f16vec3(_in_l4.xyz));
    r0.xyz = vec3((f16vec3(r0.xxx) * f16vec3(_in_l5.xyz) + f16vec3(r1.xyz)));
    r1.xyz = (_def_c4.xxy * _in_l3.xyx);
    r1.w = ps_c[1].x;
    r1 = vec4(f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xy, r1.w)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(r1.xyz)));
    oC0.w = float(float16_t(r1.w));
    r0.w = float((float16_t(_def_c4.x) + (-(float16_t(_in_l4.w)))));
    r1.xyz = vec3((f16vec3(r0.www) * f16vec3(ps_c[2].xyz)));
    r0.xyz = vec3((f16vec3(r0.xyz) * f16vec3(_in_l4.www) + f16vec3(r1.xyz)));
    r1.xyz = vec3((f16vec3(r0.xyz) + f16vec3(ps_c[0].xxx)));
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
