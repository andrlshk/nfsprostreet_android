#version 450
// PS_0685922a6064  profile=ps_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[4]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;
layout(set = 0, binding = 3) uniform sampler2D u_s1;

layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c4 = vec4(0.25, 1.0, -0.0588235296, 1.47058821);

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
    vec4 r7 = vec4(0.0);
    vec4 oC0 = vec4(0.0);
    r0.xy = (_in_l3.xy + ps_c[0].xy);
    r1.xy = (_in_l3.xy + ps_c[1].xy);
    r2.xy = (_in_l3.xy + ps_c[2].xy);
    r3.xy = (_in_l3.xy + ps_c[3].xy);
    r4 = texture(u_s1, r0.xy);
    r0 = texture(u_s0, r0.xy);
    r5 = texture(u_s1, r1.xy);
    r1 = texture(u_s0, r1.xy);
    r6 = texture(u_s1, r2.xy);
    r2 = texture(u_s0, r2.xy);
    r7 = texture(u_s1, r3.xy);
    r3 = texture(u_s0, r3.xy);
    r4.x = (r4.x + r5.x);
    r4.x = (r6.x + r4.x);
    r4.x = (r7.x + r4.x);
    r4.x = (r4.x * (-(_def_c4.x)) + _def_c4.y);
    r4.x = ps_rcp(r4.x);
    r4.w = clamp((r4.x * _def_c4.z + _def_c4.w), float(0.0), float(1.0));
    r0 = (r0.xyzw + r1.xyzw);
    r0 = (r2.xyzw + r0.xyzw);
    r0 = (r3.xyzw + r0.xyzw);
    r0 = (r0.xyzw * _def_c4.xxxx);
    r4.xyz = (r0.www * r0.xyz + r0.xyz);
    oC0 = r4.xyzw;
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
