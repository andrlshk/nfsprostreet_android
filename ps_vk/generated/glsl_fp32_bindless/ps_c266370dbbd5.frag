#version 450
// PS_c266370dbbd5  profile=ps_3_0  mode=fp32  bindless=1
#extension GL_EXT_nonuniform_qualifier : require
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 1, std140) uniform PsConsts { vec4 ps_c[9]; };
layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;
layout(set = 1, binding = 0) uniform texture2D g_tex2d[];
layout(set = 1, binding = 3) uniform sampler g_samp[];

layout(location = 3) in vec4 _in_l3;
layout(location = 4) in vec4 _in_l4;
layout(location = 5) in vec4 _in_l5;
layout(location = 6) in vec4 _in_l6;
layout(location = 7) in vec4 _in_l7;
layout(location = 0) out vec4 _out_c0;

const vec4 _def_c9 = vec4(0.0, 1.0, -0.5, 0.100000001);
const vec4 _def_c10 = vec4(0.111111112, 10.0, 0.200000003, 0.833333313);
const vec4 _def_c11 = vec4(0.833333313, 1.0, 0.300000012, 0.699999988);
const vec4 _def_c12 = vec4(-1.0, 0.0, 1.0, 0.5);
const vec4 _def_c13 = vec4(2.5, 0.0, 0.0, 0.0);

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
    r0.x = clamp(_in_l4.z, float(0.0), float(1.0));
    r1.x = max(_def_c9.w, r0.x);
    r0.x = ((-(r1.x)) + _def_c9.y);
    r0.y = (r1.x + (-(_def_c9.w)));
    r0.z = ps_rcp(_in_l5.w);
    r0.w = (_in_l5.z * r0.z + (-(ps_c[7].x)));
    r1.xy = (r0.zz * _in_l5.xy);
    r0.x = (ps_c[7].y * (-(r0.x)) + r0.w);
    r2 = _def_c12.xyzw;
    r3 = (ps_c[6].wwww * r2.xyzy + r2.yzyz);
    r4.xy = (r1.xy * (-(_def_c9.zz)) + (-(_def_c9.zz)));
    r4.w = (-(r4.y));
    r0.zw = (r3.xy + r4.xw);
    r1.zw = (r3.zw + r4.xw);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.zw);
    r5 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.y = r5.x;
    r2 = (ps_c[6].wwww * r2.yzyx + r2.wywy);
    r5.x = (r1.x * (-(_def_c9.z)));
    r5.y = (r1.y * _def_c9.z + (-(_def_c9.z)));
    r0.zw = (r2.xy + r5.xy);
    r1.zw = (r2.zw + r5.xy);
    r2.xy = (r5.xy + abs(_def_c9.zx));
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r0.zw);
    r3.z = r6.x;
    r6 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.w = r6.x;
    r3 = ((-(r0.xxxx)) + r3.xyzw);
    r3 = mix(_def_c9.xxxx, _def_c9.yyyy, vec4(greaterThanEqual(r3.xyzw, vec4(0.0))));
    r0.z = dot(r3.xyzw, r3.xyzw);
    r4.z = ((-(r4.y)) + _def_c9.y);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r4.xz);
    r0.w = ((-(r0.x)) + r3.x);
    r0.w = ((r0.w >= float(0.0)) ? (_def_c9.y) : (_def_c9.x));
    r0.z = (r0.z + r0.w);
    r5.z = (r1.x * (-(_def_c9.z)) + (-(_def_c9.z)));
    r1.xy = (r1.xy * r1.xy);
    r1.zw = (r5.zy + ps_c[8].xx);
    r3 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r1.zw = (r2.xy + (-(ps_c[8].xx)));
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r2.xy);
    r3.yz = r2.xx;
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].x], g_samp[pc.samp_idx[0].x]), r1.zw);
    r3.w = r2.x;
    r2 = ((-(r0.xxxx)) + r3.xyzw);
    r2 = mix(_def_c9.xxxx, _def_c9.yyyy, vec4(greaterThanEqual(r2.xyzw, vec4(0.0))));
    r0.x = dot(r2.xyzw, r2.xyzw);
    r0.x = (r0.z + r0.x);
    r0.zw = clamp((r1.xy * (-(r1.xy)) + _def_c9.yy), vec2(0.0), vec2(1.0));
    r0.z = (r0.z * (-(r0.w)) + _def_c9.y);
    r0.x = (r0.x * _def_c10.x + r0.z);
    r0.y = clamp((r0.y * _def_c10.y), float(0.0), float(1.0));
    r0.x = clamp((r0.x * r0.y), float(0.0), float(1.0));
    r1.xyz = dFdy(_in_l6.xyz);
    r0.y = r1.z;
    r2.xyz = dFdx(_in_l6.xyz);
    r3.xyz = (r1.yzx * r2.zxy);
    r3.xyz = (r2.yzx * r1.zxy + (-(r3.xyz)));
    r1.w = r3.y;
    r2.w = r1.w;
    r0.z = r3.z;
    r4.xy = (r0.yz * r2.wy);
    r3.w = r2.z;
    r4.xy = (r1.yw * r3.zw + (-(r4.xy)));
    r0.w = dot(r3.xyz, r3.xyz);
    r0.w = ps_rcp(r0.w);
    r4.xy = (r4.xy * r0.ww);
    r4.zw = dFdx(_in_l4.xy);
    r5.x = (dot(r4.xy, r4.zz) + _def_c9.x);
    r6.x = (dot(r4.xy, r4.ww) + _def_c9.x);
    r7.z = r1.x;
    r7.x = r3.x;
    r1.xz = (r3.zw * r7.zx);
    r7.y = r2.x;
    r0.yz = (r0.yz * r7.xy + (-(r1.xz)));
    r1.xy = (r1.yw * r7.xy);
    r1.xy = (r7.zx * r2.wy + (-(r1.xy)));
    r0.yz = (r0.ww * r0.yz);
    r1.xy = (r0.ww * r1.xy);
    r5.y = (dot(r0.yz, r4.zz) + _def_c9.x);
    r6.y = (dot(r0.yz, r4.ww) + _def_c9.x);
    r5.z = (dot(r1.xy, r4.zz) + _def_c9.x);
    r6.z = (dot(r1.xy, r4.ww) + _def_c9.x);
    r0.y = dot(r5.xyz, r5.xyz);
    r0.y = ps_rsq(r0.y);
    r0.y = ps_rcp(r0.y);
    r0.z = dot(r6.xyz, r6.xyz);
    r0.z = ps_rsq(r0.z);
    r0.z = ps_rcp(r0.z);
    r1.x = max(r0.y, r0.z);
    r0.y = ps_rcp(r1.x);
    r1.xyz = (r5.xyz * r0.yyy);
    r0.yzw = (r6.xyz * r0.yyy);
    r2 = (_in_l4.xyxx * _def_c9.yyxx + _def_c9.xxxz);
    r2 = texture(sampler2D(g_tex2d[pc.tex_idx[0].z], g_samp[pc.samp_idx[0].z]), r2.xy, r2.w);
    r2.xy = (r2.xy + _def_c9.zz);
    r2.xy = (r2.xy + r2.xy);
    r3.xyz = (r0.yzw * r2.yyy);
    r0.yzw = (r0.yzw * ps_c[1].yyy);
    r3.xyz = (r2.xxx * r1.xyz + r3.xyz);
    r0.yzw = (ps_c[1].xxx * r1.xyz + r0.yzw);
    r1.x = (dot(r2.xy, (-(r2.xy))) + _def_c9.y);
    r1.x = ps_rsq(r1.x);
    r1.x = ps_rcp(r1.x);
    r1.xyz = (r1.xxx * _in_l3.xyz + r3.xyz);
    vec3 _nrm_s_105 = r1.xyz;
    vec4 _nrm_v_105 = r1.xyzw * ps_rsq(dot(_nrm_s_105, _nrm_s_105));
    r2.xyz = _nrm_v_105.xyz;
    r0.yzw = (ps_c[1].zzz * _in_l3.xyz + r0.yzw);
    vec3 _nrm_s_107 = r0.yzw;
    vec4 _nrm_v_107 = r0.yzww * ps_rsq(dot(_nrm_s_107, _nrm_s_107));
    r1.xyz = _nrm_v_107.xyz;
    r0.y = dot(r2.xyz, r1.xyz);
    r0.y = (r0.y + _def_c10.z);
    r0.z = (r0.y * _def_c10.w);
    r0.y = clamp((r0.y * _def_c11.x + _def_c11.y), float(0.0), float(1.0));
    r1.x = max(r0.z, _def_c9.x);
    r0.x = (r0.x * r1.x);
    r0.y = (r0.y * _def_c11.z + _def_c11.w);
    r0.yzw = (r0.yyy * ps_c[5].xyz);
    r0.yzw = (r0.yzw * _def_c13.xxx);
    r0.xyz = (ps_c[4].xyz * r0.xxx + r0.yzw);
    r1.xyz = (_def_c9.yyx * _in_l4.xyx);
    r1.w = ps_c[2].x;
    r1 = texture(sampler2D(g_tex2d[pc.tex_idx[0].y], g_samp[pc.samp_idx[0].y]), r1.xy, r1.w);
    r0.xyz = (r0.xyz * r1.xyz);
    r0.w = (_def_c9.y + (-(_in_l7.x)));
    r1.xyz = (r0.www * ps_c[3].xyz);
    r0.xyz = (r0.xyz * _in_l7.xxx + r1.xyz);
    r1.xyz = (r0.xyz + ps_c[0].xxx);
    r2.x = ps_rcp(r1.x);
    r2.y = ps_rcp(r1.y);
    r2.z = ps_rcp(r1.z);
    oC0.xyz = (r0.xyz * r2.xyz);
    oC0.w = _def_c9.y;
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
