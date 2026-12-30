#version 450
// VS_60911002c7de  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[24]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 1) out vec4 _out_l1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;

const vec4 _def_c24 = vec4(-0.100000024, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c25 = vec4(-0.899999976, 1.0, 9.99999975e-05, 0.0);
const vec4 _def_c26 = vec4(0.212500006, 0.715399981, 0.0720999986, 0.0);
const vec4 _def_c27 = vec4(10.0, 0.0, 1.0, 0.0399999991);
const vec4 _def_c28 = vec4(83.3000031, 0.0, 1.0, 0.0);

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
float ps_log(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? -3.4028234e38 : log2(ax);
#else
    return log2(ax);
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    r0 = (_in_v0.xyzx * _def_c27.xxxy + _def_c27.yyyz);
    _oPos.x = dot(r0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[3].xyzw);
    r1.xy = (_in_v3.xy + vs_c[14].xy);
    _out_l3.xy = (r1.xy * vs_c[15].xx);
    r1.x = _def_c27.x;
    r1.xyz = (_in_v0.xyz * (-(r1.xxx)) + vs_c[16].xyz);
    r1.w = dot(r1.xyz, r1.xyz);
    r1.w = ps_rsq(r1.w);
    r2.x = dot(r1.xyz, _in_v1.xyz);
    _out_l7.xyz = r1.xyz;
    r1.x = (r1.w * r2.x);
    r1.y = ps_rcp(r1.w);
    _out_l3.w = (r1.x * _def_c24.x + _def_c24.y);
    r1.y = (r1.y * _def_c24.z + _def_c24.w);
    r1.y = max(r1.y, _def_c27.y);
    r1.y = min(r1.y, _def_c27.z);
    r1.y = (r1.y * vs_c[18].y);
    _out_l7.w = (r1.y * _def_c27.w);
    r1.y = ((r1.x < _def_c27.y) ? float(1.0) : float(0.0));
    r1.x = max(r1.x, _def_c27.y);
    _out_l8.w = (r1.y * _def_c25.x + _def_c25.y);
    r1.y = dot(vs_c[9].xyz, _in_v1.xyz);
    r1.y = max(r1.y, _def_c27.y);
    r1.y = min(r1.y, _def_c27.z);
    r1.yzw = (r1.yyy * vs_c[12].xyz);
    r2.x = dot(vs_c[8].xyz, _in_v1.xyz);
    r2.x = max(r2.x, _def_c27.y);
    r2.x = min(r2.x, _def_c27.z);
    r1.yzw = (vs_c[11].xyz * r2.xxx + r1.yzw);
    r2.x = dot(vs_c[10].xyz, _in_v1.xyz);
    r2.x = max(r2.x, _def_c27.y);
    r2.x = min(r2.x, _def_c27.z);
    r1.yzw = (vs_c[13].xyz * r2.xxx + r1.yzw);
    r1.x = min(r1.x, _def_c27.z);
    r1.x = (r1.x + _def_c25.z);
    r1.x = ps_log(r1.x);
    r2.xy = (r1.xx * vs_c[17].xz);
    r1.x = exp2(r2.x);
    r2.x = exp2(r2.y);
    r1.x = min(r1.x, vs_c[19].x);
    r1.x = (r1.x * vs_c[19].z);
    r3 = vs_c[21].xyzw;
    r3 = (r1.xxxx * r3.xyzw + vs_c[20].xyzw);
    r1.x = (r1.x * vs_c[18].w);
    _out_l0.xyz = (r1.yzw * r3.xyz);
    r1.y = dot(_def_c26.xyz, r1.yzw);
    _out_l0.w = r3.w;
    r1.z = min(r2.x, vs_c[19].y);
    r1.z = (r1.z * vs_c[19].w);
    r2.xyz = vs_c[23].xyz;
    _out_l1.xyz = (r1.zzz * r2.xyz + vs_c[22].xyz);
    _out_l1.w = (r1.x * r1.y + vs_c[18].z);
    _out_l5.x = dot(r0.xyzw, vs_c[4].xyzw);
    _out_l5.y = dot(r0.xyzw, vs_c[5].xyzw);
    _out_l5.z = dot(r0.xyzw, vs_c[6].xyzw);
    _out_l5.w = dot(r0.xyzw, vs_c[7].xyzw);
    _out_l3.z = _in_v2.x;
    _out_l4 = (_in_v0.xyzx * _def_c28.xxxy + _def_c28.yyyz);
    _out_l8.xyz = _in_v1.xyz;
    gl_Position = _oPos;
}
