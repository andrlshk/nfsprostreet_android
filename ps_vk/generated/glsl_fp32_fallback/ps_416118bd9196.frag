#version 450
// PS_416118bd9196  profile=ps_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[5]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;

layout(location = 0) in vec4 _in_l0;
layout(location = 3) in vec4 _in_l3;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c5 = vec4(0.0, 0.200000003, 0.833333313, 1.0);
const vec4 _def_c6 = vec4(0.300000012, 0.699999988, 2.5, 0.0);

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
    vec4 oC0 = vec4(0.0);
    r0.w = (_in_l3.z + _def_c5.y);
    r0.x = clamp((r0.w * _def_c5.z + _def_c5.w), float(0.0), float(1.0));
    r0.y = (r0.w * _def_c5.z);
    r0.x = (r0.x * _def_c6.x + _def_c6.y);
    r1.xyz = (r0.xxx * ps_c[3].xyz);
    r1.xyz = (r1.xyz * _def_c6.zzz);
    r1.w = max(r0.y, _def_c5.x);
    r0.xyz = (ps_c[2].xyz * r1.www + r1.xyz);
    r1.xy = _in_l3.xy;
    r1.z = _def_c5.x;
    r1.w = ps_c[4].x;
    r1 = texture(u_s0, r1.xy, r1.w);
    r0.xyz = (r0.xyz * r1.xyz);
    r1.w = (r1.w * _in_l0.x);
    r0.w = ((-(_in_l0.y)) + _def_c5.w);
    r2.xyz = (r0.www * ps_c[1].xyz);
    r0.xyz = (r0.xyz * _in_l0.yyy + r2.xyz);
    r2.xyz = (r0.xyz + ps_c[0].xxx);
    r3.x = ps_rcp(r2.x);
    r3.y = ps_rcp(r2.y);
    r3.z = ps_rcp(r2.z);
    r1.xyz = (r0.xyz * r3.xyz);
    oC0 = r1.xyzw;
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
