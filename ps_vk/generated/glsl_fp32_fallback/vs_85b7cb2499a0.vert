#version 450
// VS_85b7cb2499a0  profile=vs_3_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[13]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v3;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;

const vec4 _def_c13 = vec4(1.0, 0.0, 0.0, 0.0);
const vec4 _def_c14 = vec4(1.20000005, 1.5, 1.32192802, 3.25);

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    vec3 _nrm_s_3 = _in_v3.xyz;
    vec4 _nrm_v_3 = _in_v3.xyzw * ps_rsq(dot(_nrm_s_3, _nrm_s_3));
    r0.xyz = _nrm_v_3.xyz;
    r0.x = dot(r0.xyz, vs_c[8].xyz);
    _out_l3.z = clamp((r0.x * _def_c14.x), float(0.0), float(1.0));
    r0.x = (_def_c14.y * _in_v1.y);
    r1.x = ps_pow(r0.x, _def_c14.z);
    r0.xyz = (r1.xxx * vs_c[11].xyz);
    _out_l4.xyz = (r0.xyz * _def_c14.www);
    _out_l5.xyz = (r1.xxx * vs_c[12].xyz);
    _out_l3.w = r1.x;
    _out_l6.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    r0.z = dot(_in_v0.xyzw, vs_c[7].xyzw);
    r0.w = ps_rcp(r0.z);
    r0.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    r0.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    r1.xy = (r0.ww * r0.xy);
    _out_l6.xyw = r0.xyz;
    r0.xy = (r1.xy * r1.xy);
    r0.xy = (r0.xy * (-(r0.xy)) + _def_c13.xx);
    r0.xy = max(r0.xy, _def_c13.yy);
    _out_l5.w = (r0.x * (-(r0.y)) + _def_c13.x);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[9].x);
    _oPos.z = r0.x;
    r0.x = clamp((r0.y * vs_c[9].y), float(0.0), float(1.0));
    r0.x = ((-(r0.x)) + _def_c13.x);
    r1.x = ps_pow(r0.x, vs_c[9].w);
    r0.x = (r1.x * vs_c[9].z);
    r1.x = _def_c13.x;
    _out_l4.w = (r0.x * (-(vs_c[10].x)) + r1.x);
    _out_l3.xy = _in_v2.xy;
    gl_Position = _oPos;
}
