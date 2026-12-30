#version 450
// VS_767a6ecbace2  profile=vs_1_1  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[15]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 8) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 1) out vec4 _out_l1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 7) out vec4 _out_l7;

const vec4 _def_c15 = vec4(0.0, 0.159154937, 0.25, 0.5);
const vec4 _def_c16 = vec4(6.28318548, -3.14159274, -2.52398507e-07, 2.47609005e-05);
const vec4 _def_c17 = vec4(-0.00138883968, 0.0416666418, 1.0, 0.649999976);
const vec4 _def_c18 = vec4(0.5, -0.5, -0.0500000007, 0.0500000007);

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l7 = vec4(0.0);
    r0.xy = (_in_v3.zz * _def_c15.yy + _def_c15.zw);
    r1.xy = fract(r0.xy);
    r0.xy = (r1.xy * _def_c16.xx + _def_c16.yy);
    r0.xy = (r0.xy * r0.xy);
    r0.zw = (r0.xy * _def_c16.zz + _def_c16.ww);
    r0.zw = (r0.xy * r0.zw + _def_c17.xx);
    r0.zw = (r0.xy * r0.zw + _def_c17.yy);
    r0.zw = (r0.xy * r0.zw + (-(_def_c15.ww)));
    r0.xy = (r0.xy * r0.zw + _def_c17.zz);
    r0.z = ((-(r0.y)) + _def_c17.z);
    r1.xyz = (r0.zzz * vs_c[14].xyz);
    r2.x = (r1.x * vs_c[14].x + r0.y);
    r0.xzw = (r0.xxx * vs_c[14].xyz);
    r2.y = (r1.y * vs_c[14].x + (-(r0.w)));
    r2.z = (r1.z * vs_c[14].x + r0.z);
    r3.x = dot(vs_c[7].xyz, r2.xyz);
    r2.x = dot(vs_c[8].xyz, r2.xyz);
    r4.y = (r1.y * vs_c[14].y + r0.y);
    r5.z = (r1.z * vs_c[14].z + r0.y);
    r4.x = (r1.x * vs_c[14].y + r0.w);
    r4.z = (r1.z * vs_c[14].y + (-(r0.x)));
    r3.y = dot(vs_c[7].xyz, r4.xyz);
    r2.y = dot(vs_c[8].xyz, r4.xyz);
    r5.x = (r1.x * vs_c[14].z + (-(r0.z)));
    r5.y = (r1.y * vs_c[14].z + r0.x);
    r3.z = dot(vs_c[7].xyz, r5.xyz);
    r2.z = dot(vs_c[8].xyz, r5.xyz);
    r0.xyz = (r3.xyz + (-(vs_c[7].xyz)));
    r0.w = ((_def_c15.x < _in_v3.z) ? float(1.0) : float(0.0));
    r0.xyz = (r0.www * r0.xyz + vs_c[7].xyz);
    r1.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    r1.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    r1.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    r3.xyz = ((-(r1.xyz)) + vs_c[11].xyz);
    r1.xyz = ((-(r1.xyz)) + vs_c[13].xyz);
    r1.w = dot(r3.xyz, r3.xyz);
    r1.w = ps_rsq(r1.w);
    r3.xyz = (r3.xyz * r1.www);
    r4.x = dot(r3.xyz, r0.xyz);
    r2.xyz = (r2.xyz + (-(vs_c[8].xyz)));
    r2.xyz = (r0.www * r2.xyz + vs_c[8].xyz);
    r4.y = dot(r3.xyz, r2.xyz);
    r4.z = dot(r3.xyz, (-(vs_c[9].xyz)));
    r0.w = dot(r1.xyz, r1.xyz);
    r0.w = ps_rsq(r0.w);
    r1.xyz = (r1.xyz * r0.www);
    r3.x = dot(r1.xyz, r0.xyz);
    r3.y = dot(r1.xyz, r2.xyz);
    r2.xyz = (r2.xyz * _in_v3.yyy);
    r3.z = dot(r1.xyz, (-(vs_c[9].xyz)));
    r1.xyz = (r4.xyz + r3.xyz);
    _out_l5.xyz = r3.xyz;
    _out_l7.xyz = (r1.xyz * _def_c15.www);
    r1 = (_in_v1.xyzw + _in_v1.xyzw);
    r1 = max(r1.xyzw, _def_c15.xxxx);
    _out_l0 = min(r1.xyzw, _def_c17.zzzz);
    _out_l3.xy = (_in_v2.xy + vs_c[10].xy);
    r0.xyz = (r0.xyz * _in_v3.xxx + r2.xyz);
    r0.xyz = (r0.xyz + _in_v0.xyz);
    r0.w = _in_v0.w;
    r1.w = dot(r0.xyzw, vs_c[3].xyzw);
    r2.x = ps_rcp(r1.w);
    r1.x = dot(r0.xyzw, vs_c[0].xyzw);
    r1.y = dot(r0.xyzw, vs_c[1].xyzw);
    r1.z = dot(r0.xyzw, vs_c[2].xyzw);
    r0.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r2.y = ps_rcp(r0.w);
    r0.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    r0.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    r2.yz = (r2.yy * r0.xy);
    r2.xy = (r1.xy * r2.xx + (-(r2.yz)));
    r2.xy = (r2.xy * r2.xy);
    r2.x = (r2.y + r2.x);
    r2.x = ps_rsq(r2.x);
    r2.y = ps_rcp(r2.x);
    r2.y = min(r2.y, _def_c17.w);
    r2.x = (r2.x * r2.y);
    r0.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r1 = (r1.xyzw + (-(r0.xyzw)));
    r0 = (r2.xxxx * r1.xyzw + r0.xyzw);
    r1.x = ps_rcp(r0.w);
    r1.yz = (r0.xy * r1.xx);
    r1.x = (r0.z * r1.x);
    _oPos = r0.xyzw;
    _out_l4.xy = (r1.yz * _def_c18.xy + _def_c18.xx);
    r0.x = (r1.x * _def_c18.z + _def_c18.w);
    _out_l4.z = r1.x;
    r0.x = max(r0.x, _def_c15.x);
    _out_l4.w = min(r0.x, _def_c17.z);
    _out_l1.xyz = vs_c[12].xyz;
    gl_Position = _oPos;
}
