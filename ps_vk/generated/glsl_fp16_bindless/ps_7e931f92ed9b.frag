#version 450
// PS_7e931f92ed9b  profile=ps_2_0  mode=fp16  bindless=1
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[1]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c0 = vec4(-0.0627449974, -0.50195998, -0.50195998, 1.0);
const vec4 _def_c1 = vec4(1.1641444, -0.0017889, 1.59578621, 0.0);
const vec4 _def_c2 = vec4(1.1641444, -0.391442806, -0.813482106, 0.0);
const vec4 _def_c3 = vec4(1.1641444, 2.0178256, -0.00124580006, 0.0);


void main() {
    f16vec4 r0 = f16vec4(0.0);
    f16vec4 r1 = f16vec4(0.0);
    f16vec4 r2 = f16vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), _in_l3.xy));
    r1 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), _in_l3.xy));
    r2 = f16vec4(texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), _in_l3.xy));
    r0.y = r1.x;
    r0.z = r2.x;
    r0.xyz = (r0.xyz + f16vec3(_def_c0.xyz));
    r1.x = dot(r0.xyz, f16vec3(_def_c1.xyz));
    r1.y = dot(r0.xyz, f16vec3(_def_c2.xyz));
    r1.z = dot(r0.xyz, f16vec3(_def_c3.xyz));
    r1.w = float16_t(_def_c0.w);
    oC0 = vec4(r1.xyzw);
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
