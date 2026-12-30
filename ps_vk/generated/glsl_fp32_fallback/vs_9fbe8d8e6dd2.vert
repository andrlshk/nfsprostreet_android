#version 450
// VS_9fbe8d8e6dd2  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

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

const vec4 _def_c87 = vec4(15.1000004, 4.0, 1.0, 0.0);
const vec4 _def_c88 = vec4(10.0, 0.0, 1.0, 8.32999992);
const vec4 _def_c89 = vec4(-0.100000024, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c90 = vec4(0.0399999991, -0.899999976, 1.0, 9.99999975e-05);
const vec4 _def_c91 = vec4(0.212500006, 0.715399981, 0.0720999986, 0.0);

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
ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    r0.xyz = (_in_v0.xyx * _def_c88.xxy + _def_c88.yyz);
    r0.w = (_in_v2.z * _def_c87.x);
    r1.x = fract(r0.w);
    r1.y = (r0.w + (-(r1.x)));
    r1.x = (((-(r1.x)) < r1.x) ? float(1.0) : float(0.0));
    r0.w = ((r0.w < (-(r0.w))) ? float(1.0) : float(0.0));
    r0.w = (r0.w * r1.x + r1.y);
    r0.w = (r0.w * _def_c87.y);
    a0.x = int(floor(r0.w + 0.5));
    r1.zw = _def_c87.zw;
    r1.xyz = (vs_c[clamp(3 + a0.x, 0, 255)].xyx * r1.zzw + r1.wwz);
    r0.w = dot(r0.xyz, r1.xyz);
    r1 = (_in_v0.xyzx * _def_c88.xxxy + _def_c88.yyyz);
    r0.x = dot(r1.xyzw, vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    r0.y = dot(r1.xyzw, vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    r0.z = dot(r1.xyzw, vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    _oPos.x = dot(r0.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[65].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[66].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[67].xyzw);
    _out_l4.xyz = (r0.xyz * _def_c88.www);
    r1.xy = (_in_v3.xy + vs_c[78].xy);
    _out_l3.y = (r1.y * vs_c[clamp(3 + a0.x, 0, 255)].w + vs_c[clamp(3 + a0.x, 0, 255)].z);
    _out_l3.x = r1.x;
    r1.xyz = ((-(r0.xyz)) + vs_c[79].xyz);
    r1.w = dot(r1.xyz, r1.xyz);
    r1.w = ps_rsq(r1.w);
    r2.x = dot(_in_v1.xyz, vs_c[clamp(0 + a0.x, 0, 255)].xyz);
    r2.y = dot(_in_v1.xyz, vs_c[clamp(1 + a0.x, 0, 255)].xyz);
    r2.z = dot(_in_v1.xyz, vs_c[clamp(2 + a0.x, 0, 255)].xyz);
    r2.w = dot(r1.xyz, r2.xyz);
    _out_l7.xyz = r1.xyz;
    r1.x = (r1.w * r2.w);
    r1.y = ps_rcp(r1.w);
    _out_l3.w = (r1.x * _def_c89.x + _def_c89.y);
    r1.y = (r1.y * _def_c89.z + _def_c89.w);
    r1.y = max(r1.y, _def_c87.w);
    r1.y = min(r1.y, _def_c87.z);
    r1.y = (r1.y * vs_c[81].y);
    _out_l7.w = (r1.y * _def_c90.x);
    r1.y = ((r1.x < _def_c87.w) ? float(1.0) : float(0.0));
    r1.x = max(r1.x, _def_c87.w);
    _out_l8.w = (r1.y * _def_c90.y + _def_c90.z);
    r1.y = dot(vs_c[73].xyz, r2.xyz);
    r1.y = max(r1.y, _def_c87.w);
    r1.y = min(r1.y, _def_c87.z);
    r1.yzw = (r1.yyy * vs_c[76].xyz);
    r2.w = dot(vs_c[72].xyz, r2.xyz);
    r2.w = max(r2.w, _def_c87.w);
    r2.w = min(r2.w, _def_c87.z);
    r1.yzw = (vs_c[75].xyz * r2.www + r1.yzw);
    r2.w = dot(vs_c[74].xyz, r2.xyz);
    _out_l8.xyz = r2.xyz;
    r2.x = max(r2.w, _def_c87.w);
    r2.x = min(r2.x, _def_c87.z);
    r1.yzw = (vs_c[77].xyz * r2.xxx + r1.yzw);
    r1.x = min(r1.x, _def_c87.z);
    r1.x = (r1.x + _def_c90.w);
    r1.x = ps_log(r1.x);
    r2.xy = (r1.xx * vs_c[80].xz);
    r1.x = exp2(r2.x);
    r2.x = exp2(r2.y);
    r1.x = min(r1.x, vs_c[82].x);
    r1.x = (r1.x * vs_c[82].z);
    r3 = vs_c[84].xyzw;
    r3 = (r1.xxxx * r3.xyzw + vs_c[83].xyzw);
    r1.x = (r1.x * vs_c[81].w);
    _out_l0.xyz = (r1.yzw * r3.xyz);
    r1.y = dot(_def_c91.xyz, r1.yzw);
    _out_l0.w = r3.w;
    r1.z = min(r2.x, vs_c[82].y);
    r1.z = (r1.z * vs_c[82].w);
    r2.xyz = vs_c[86].xyz;
    _out_l1.xyz = (r1.zzz * r2.xyz + vs_c[85].xyz);
    _out_l1.w = (r1.x * r1.y + vs_c[81].z);
    _out_l5.x = dot(r0.xyzw, vs_c[68].xyzw);
    _out_l5.y = dot(r0.xyzw, vs_c[69].xyzw);
    _out_l5.z = dot(r0.xyzw, vs_c[70].xyzw);
    _out_l5.w = dot(r0.xyzw, vs_c[71].xyzw);
    _out_l3.z = _in_v2.x;
    _out_l4.w = _def_c87.z;
    gl_Position = _oPos;
}
