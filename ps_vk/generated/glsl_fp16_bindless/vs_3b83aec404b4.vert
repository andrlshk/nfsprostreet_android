#version 450
// VS_3b83aec404b4  profile=vs_3_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[14]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v2;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v3;
layout(location = 10) in vec4 _in_v4;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;

const vec4 _def_c14 = vec4(2.0, -1.0, 6.28318548, -3.14159274);
const vec4 _def_c15 = vec4(2.9000001, 0.5, 0.0, 0.159154937);
const vec4 _def_c16 = vec4(0.200000003, 0.800000012, 0.0250000004, 0.0);
const vec4 _def_c17 = vec4(1.0, 0.0, 0.0, 0.0);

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    r0.x = ((-(_def_c14.y)) + (-(_in_v3.y)));
    r0.x = ps_rsq(r0.x);
    r0.x = ps_rcp(r0.x);
    r0.y = ps_rsq(_in_v3.y);
    r0.y = ps_rcp(r0.y);
    r0.x = min(r0.x, r0.y);
    r0.z = (_def_c16.x * _in_v3.y);
    r0.x = max(r0.x, r0.z);
    r0.z = ((_in_v4.x >= _def_c16.y) ? float(1.0) : float(0.0));
    r0.w = ((-(r0.z)) + (-(_def_c14.y)));
    r0.x = (r0.x * r0.w);
    r0.x = (r0.z * r0.y + r0.x);
    r0.y = dot(_in_v0.xyzw, vs_c[9].xyzw);
    r0.y = fract(r0.y);
    r0.y = (r0.y * _def_c15.x);
    r0.y = (vs_c[11].x * _in_v4.x + r0.y);
    r0.z = fract(r0.y);
    r0.w = (r0.y + (-(r0.z)));
    r0.z = (((-(r0.z)) < r0.z) ? float(1.0) : float(0.0));
    r1.x = ((r0.y < (-(r0.y))) ? float(1.0) : float(0.0));
    r0.z = (r1.x * r0.z + r0.w);
    r0.y = (r0.y + (-(r0.z)));
    r0.z = (r0.z * _def_c15.y);
    r0.y = (r0.y * _def_c14.x + _def_c14.y);
    r0.w = fract(abs(r0.z));
    r0.z = ((r0.z >= (-(r0.z))) ? float(1.0) : float(0.0));
    r1.x = mix((-(r0.w)), r0.w, r0.z);
    r0.z = (r1.x + r1.x);
    r0.z = ((_def_c15.z < r0.z) ? float(1.0) : float(0.0));
    r1.x = mix((-(r0.y)), r0.y, r0.z);
    r0.y = (r1.x * _def_c15.w + _def_c15.y);
    r0.y = fract(r0.y);
    r0.y = (r0.y * _def_c14.z + _def_c14.w);
    r1.xy = vec2(cos(r0.y), sin(r0.y));
    r0.y = (_def_c16.x * _in_v4.y);
    r0.yz = (r1.xy * r0.yy);
    r1.xy = (r1.xy * _in_v3.yy);
    r0.xy = (r0.xx * r0.yz);
    r0.zw = (r1.xy * _in_v0.xy);
    r0.w = (r0.w * _def_c16.z);
    r0.z = (r0.z * _def_c16.z + (-(r0.w)));
    r1.x = (r0.z + _in_v0.x);
    r0.y = (r0.y * r1.x);
    r0.x = (r0.x * _in_v0.y + r0.y);
    r1.y = (r0.x + _in_v0.y);
    r1.zw = _in_v0.zw;
    _oPos.x = dot(r1.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r1.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(r1.xyzw, vs_c[3].xyzw);
    r0.x = dot(vs_c[10].xyzw, _in_v2.xyzw);
    r0.x = ((_def_c15.z < r0.x) ? float(1.0) : float(0.0));
    r2 = mix((-(_in_v2.xyzw)), _in_v2.xyzw, r0.xxxx);
    r0.x = dot(r2.xyzw, r2.xyzw);
    r0.x = ps_rsq(r0.x);
    r0 = (r2.xyzw * r0.xxxx);
    _out_l4.z = dot(r0.xyzw, vs_c[10].xyzw);
    _out_l3 = r0.xyzw;
    _out_l5.w = dot(r1.xyzw, vs_c[7].xyzw);
    r0.x = dot(r1.xyzw, vs_c[2].xyzw);
    _out_l6 = r1.xyzw;
    r0.y = ((-(r0.x)) + vs_c[12].x);
    _oPos.z = r0.x;
    r0.x = clamp((r0.y * vs_c[12].y), float(0.0), float(1.0));
    r0.x = ((-(r0.x)) + (-(_def_c14.y)));
    r1.x = ps_pow(r0.x, vs_c[12].w);
    r0.x = (r1.x * vs_c[12].z);
    r0.y = _def_c14.y;
    _out_l7.x = (r0.x * (-(vs_c[13].x)) + (-(r0.y)));
    _out_l4.xyw = (_def_c17.xxy * _in_v3.xyx);
    _out_l5.xyz = _in_v1.xyz;
    gl_Position = _oPos;
}
