#version 450
// PS_eb7bac75a3ce  profile=ps_3_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[13]; };
layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;
layout(set = 0, binding = 2) uniform sampler2D u_s0;
layout(set = 0, binding = 3) uniform sampler2D u_s1;
layout(set = 0, binding = 4) uniform sampler2D u_s2;
layout(set = 0, binding = 5) uniform sampler2D u_s3;
layout(set = 0, binding = 6) uniform sampler2D u_s4;
layout(set = 0, binding = 7) uniform sampler2D u_s5;

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 8) in vec4 _in_l8;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c13 = vec4(1.0, 0.0, 0.699999988, 0.5);
const vec4 _def_c14 = vec4(0.100000001, -1.0, 0.0, 1.0);
const vec4 _def_c15 = vec4(0.111111112, 10.0, 0.200000003, 0.833333313);
const vec4 _def_c16 = vec4(14.0, 7.0, 1.5, 0.680000007);
const vec4 _def_c17 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c18 = vec4(0.0, 1.0, -1.0, 0.5);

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
    r0.x = ps_pow(abs(_in_l5.z), _def_c16.x);
    r0.x = ((-(r0.x)) + _def_c13.x);
    r1.xy = _in_l4.xy;
    r2.xyz = (_def_c13.xxy * _in_l3.zwx);
    r2.w = ps_c[7].x;
    r1.zw = r2.zw;
    r2 = texture(u_s2, r2.xy, r2.w);
    r3 = texture(u_s3, r1.xy, r1.w);
    r1 = texture(u_s4, r1.xy, r1.w);
    r0.y = dot(r1.xyz, r1.xyz);
    r0.y = ps_rsq(r0.y);
    r0.zw = (r1.xy * (-(r0.yy)) + r3.xy);
    r1.xy = (r1.xy * r0.yy);
    r0.xy = (r0.xx * r0.zw + r1.xy);
    r0.xy = (r0.xy + (-(_def_c13.ww)));
    r0.xy = (r0.xy + r0.xy);
    r0.z = (dot(r0.xy, (-(r0.xy))) + _def_c13.x);
    r0.xy = (r0.xy * ps_c[3].xx);
    r0.z = ps_rsq(r0.z);
    r0.w = ps_rcp(r0.z);
    vec3 _nrm_s_20 = r0.xyw;
    vec4 _nrm_v_20 = r0.xyww * ps_rsq(dot(_nrm_s_20, _nrm_s_20));
    r1.xyz = _nrm_v_20.xyz;
    r0.x = dot(_in_l6.xyzw, _in_l6.xyzw);
    r0.x = ps_rsq(r0.x);
    r0.xyz = (r0.xxx * _in_l6.xyz);
    vec3 _nrm_s_24 = _in_l5.xyz;
    vec4 _nrm_v_24 = _in_l5.xyzw * ps_rsq(dot(_nrm_s_24, _nrm_s_24));
    r3.xyz = _nrm_v_24.xyz;
    r4.xyz = (r0.yzx * r3.zxy);
    r4.xyz = (r3.yzx * r0.zxy + (-(r4.xyz)));
    r4.xyz = (r4.xyz * _in_l6.www);
    r4.xyz = (r1.yyy * r4.xyz);
    r0.xyz = (r1.xxx * r0.xyz + r4.xyz);
    r0.xyz = (r1.zzz * r3.xyz + r0.xyz);
    r1.x = dot(r0.xyz, ps_c[0].xyz);
    r1.y = dot(r0.xyz, ps_c[1].xyz);
    r1.z = dot(r0.xyz, ps_c[2].xyz);
    vec3 _nrm_s_34 = r1.xyz;
    vec4 _nrm_v_34 = r1.xyzw * ps_rsq(dot(_nrm_s_34, _nrm_s_34));
    r0.xyz = _nrm_v_34.xyz;
    r0.x = dot(r0.xyz, ps_c[4].xyz);
    r1.x = ps_pow(abs(r0.z), _def_c16.y);
    r0.y = clamp(r0.x, float(0.0), float(1.0));
    r0.x = (r0.x + _def_c15.z);
    r1.y = max(_def_c14.x, r0.y);
    r0.y = ((-(r1.y)) + _def_c13.x);
    r0.z = (r1.y + (-(_def_c14.x)));
    r0.w = ps_rcp(_in_l7.w);
    r1.y = (_in_l7.z * r0.w + (-(ps_c[12].x)));
    r0.y = (ps_c[12].y * (-(r0.y)) + r1.y);
    r1.w = ps_c[11].w;
    r3 = (r1.wwww * _def_c18.xyxz + _def_c18.wxwx);
    r1.yz = (_def_c13.ww * _in_l7.xy);
    r4.x = (r0.w * r1.y);
    r4.y = (r1.z * (-(r0.w)) + _def_c13.w);
    r3 = (r3.xyzw + r4.xyxy);
    r4.xw = (r4.xy + _def_c13.wy);
    r5 = texture(u_s0, r3.xy);
    r5.z = r5.x;
    r3 = texture(u_s0, r3.zw);
    r5.w = r3.x;
    r3 = (r1.wwww * _def_c14.yzwz + _def_c14.zwzw);
    r6.xy = (r1.yz * r0.ww + _def_c13.ww);
    r4.z = (r1.y * r0.w + _def_c13.w);
    r6.w = (-(r6.y));
    r1.yz = (r3.xy + r6.xw);
    r3.xy = (r3.zw + r6.xw);
    r7 = texture(u_s0, r1.yz);
    r5.x = r7.x;
    r3 = texture(u_s0, r3.xy);
    r5.y = r3.x;
    r3 = ((-(r0.yyyy)) + r5.xyzw);
    r3 = mix(_def_c13.yyyy, _def_c13.xxxx, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r0.w = dot(r3.xyzw, r3.xyzw);
    r6.z = ((-(r6.y)) + _def_c13.x);
    r3 = texture(u_s0, r6.xz);
    r1.y = ((-(r0.y)) + r3.x);
    r1.y = ((r1.y >= float(0.0)) ? (_def_c13.x) : (_def_c13.y));
    r0.w = (r0.w + r1.y);
    r1.yz = (r4.zy + ps_c[5].xx);
    r3 = texture(u_s0, r1.yz);
    r1.yz = (r4.xw + (-(ps_c[5].xx)));
    r4 = texture(u_s0, r4.xw);
    r3.yz = r4.xx;
    r4 = texture(u_s0, r1.yz);
    r3.w = r4.x;
    r3 = ((-(r0.yyyy)) + r3.xyzw);
    r3 = mix(_def_c13.yyyy, _def_c13.xxxx, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r0.y = dot(r3.xyzw, r3.xyzw);
    r0.y = (r0.w + r0.y);
    r0.y = (r0.y * _def_c15.x + _in_l8.w);
    r0.z = clamp((r0.z * _def_c15.y), float(0.0), float(1.0));
    r0.y = clamp((r0.y * r0.z), float(0.0), float(1.0));
    r0.z = (r0.x * _def_c15.w);
    r0.x = clamp((r0.x * _def_c17.x + _def_c17.y), float(0.0), float(1.0));
    r1.y = max(r0.z, _def_c13.y);
    r0.y = (r0.y * r1.y);
    r0.x = (r0.x * _def_c17.z + _def_c17.w);
    r0.xzw = (r0.xxx * ps_c[10].xyz);
    r1.yzw = (ps_c[9].xyz * r0.yyy + r0.xzw);
    r0.xyz = (r0.xzw * _def_c16.zzz + r1.yzw);
    r3.xyz = (_in_l3.yxx * _def_c13.xxy + _def_c13.zwy);
    r3.w = ps_c[7].x;
    r3 = texture(u_s1, r3.xy, r3.w);
    r4.xyz = (_def_c13.xxy * _in_l3.xyx);
    r4.w = ps_c[7].x;
    r4 = texture(u_s1, r4.xy, r4.w);
    r1.yzw = (r3.xyz * _def_c16.www + (-(r4.xyz)));
    r3 = texture(u_s5, _in_l4.zw);
    r0.w = (r3.y * _def_c16.z);
    r1.yzw = (r0.www * r1.yzw + r4.xyz);
    r3.xyz = mix(r2.xyz, r1.yzw, r1.xxx);
    r1.xyz = (r3.xyz * _in_l8.yyy);
    r0.xyz = clamp((r3.xyz * r0.xyz + r1.xyz), vec3(0.0), vec3(1.0));
    r0.w = (_def_c13.x + (-(_in_l8.z)));
    r1.xyz = (r0.www * ps_c[8].xyz);
    r0.xyz = (r0.xyz * _in_l8.zzz + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[6].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = (r0.xyz * r2.xyz);
    oC0.w = _def_c13.x;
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
