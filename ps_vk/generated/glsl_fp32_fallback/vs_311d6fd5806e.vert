#version 450
// VS_311d6fd5806e  profile=vs_3_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 4) in vec4 _in_v2;
layout(location = 5) in vec4 _in_v3;
layout(location = 7) in vec4 _in_v4;
layout(location = 0) out vec4 _out_l0;
layout(location = 1) out vec4 _out_l1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;
layout(location = 9) out vec4 _out_l9;

const vec4 _def_c80 = vec4(15.1000004, 4.0, 1.0, 0.0);
const vec4 _def_c81 = vec4(10.0, 0.0, 1.0, 8.32999992);
const vec4 _def_c82 = vec4(-0.100000024, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c83 = vec4(0.0399999991, -0.899999976, 1.0, 9.99999975e-05);
const vec4 _def_c84 = vec4(0.99999994, 0.0, 0.0, 0.0);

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
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    _out_l9 = vec4(0.0);
    r0.x = (_def_c80.x * _in_v3.z);
    r0.y = fract(r0.x);
    r0.z = (r0.x + (-(r0.y)));
    r0.y = (((-(r0.y)) < r0.y) ? float(1.0) : float(0.0));
    r0.x = ((r0.x < (-(r0.x))) ? float(1.0) : float(0.0));
    r0.x = (r0.x * r0.y + r0.z);
    r0.x = (r0.x * _def_c80.y);
    a0.x = int(floor(r0.x + 0.5));
    _out_l9.x = dot(_in_v2.xyz, vs_c[clamp(0 + a0.x, 0, 255)].xyz);
    _out_l9.y = dot(_in_v2.xyz, vs_c[clamp(1 + a0.x, 0, 255)].xyz);
    _out_l9.z = dot(_in_v2.xyz, vs_c[clamp(2 + a0.x, 0, 255)].xyz);
    r0.xyz = (_in_v0.xyx * _def_c81.xxy + _def_c81.yyz);
    r1.zw = _def_c80.zw;
    r1.xyz = (vs_c[clamp(3 + a0.x, 0, 255)].xyx * r1.zzw + r1.wwz);
    r0.w = dot(r0.xyz, r1.xyz);
    r1 = (_in_v0.xyzx * _def_c81.xxxy + _def_c81.yyyz);
    r0.x = dot(r1.xyzw, vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    r0.y = dot(r1.xyzw, vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    r0.z = dot(r1.xyzw, vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    _oPos.x = dot(r0.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[65].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[66].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[67].xyzw);
    _out_l4.xyz = (r0.xyz * _def_c81.www);
    r1.x = dot(_in_v1.xyz, vs_c[clamp(0 + a0.x, 0, 255)].xyz);
    r1.y = dot(_in_v1.xyz, vs_c[clamp(1 + a0.x, 0, 255)].xyz);
    r1.z = dot(_in_v1.xyz, vs_c[clamp(2 + a0.x, 0, 255)].xyz);
    r2.xyz = ((-(r0.xyz)) + vs_c[72].xyz);
    r1.w = dot(r2.xyz, r1.xyz);
    _out_l8.xyz = r1.xyz;
    r1.x = dot(r2.xyz, r2.xyz);
    _out_l7.xyz = r2.xyz;
    r1.x = ps_rsq(r1.x);
    r1.y = (r1.w * r1.x);
    r1.x = ps_rcp(r1.x);
    _out_l3.w = (r1.y * _def_c82.x + _def_c82.y);
    r1.x = clamp((r1.x * _def_c82.z + _def_c82.w), float(0.0), float(1.0));
    r1.x = (r1.x * vs_c[74].y);
    _out_l7.w = (r1.x * _def_c83.x);
    r1.x = ((r1.y < _def_c80.w) ? float(1.0) : float(0.0));
    r1.y = clamp(r1.y, float(0.0), float(1.0));
    _out_l8.w = (r1.x * _def_c83.y + _def_c83.z);
    r1.x = (r1.y + _def_c83.w);
    r1.x = ps_log(r1.x);
    r1.xy = (r1.xx * vs_c[73].xz);
    r1.x = exp2(r1.x);
    r1.y = exp2(r1.y);
    r1.x = min(r1.x, vs_c[75].x);
    r1.x = (r1.x * vs_c[75].z);
    r2.xyz = vs_c[77].xyz;
    _out_l0.xyz = (r1.xxx * r2.xyz + vs_c[76].xyz);
    r1.x = (r1.x * vs_c[74].w + vs_c[74].z);
    r1.y = min(r1.y, vs_c[75].y);
    r1.y = (r1.y * vs_c[75].w);
    r2.xyz = vs_c[79].xyz;
    _out_l1.xyz = (r1.yyy * r2.xyz + vs_c[78].xyz);
    _out_l1.w = (r1.x * _def_c84.x);
    _out_l5.x = dot(r0.xyzw, vs_c[68].xyzw);
    _out_l5.y = dot(r0.xyzw, vs_c[69].xyzw);
    _out_l5.z = dot(r0.xyzw, vs_c[70].xyzw);
    _out_l5.w = dot(r0.xyzw, vs_c[71].xyzw);
    _out_l0.w = _in_v3.w;
    _out_l3.xy = _in_v4.xy;
    _out_l3.z = _in_v3.x;
    _out_l4.w = _in_v0.w;
    _out_l9.w = _in_v2.w;
    gl_Position = _oPos;
}
