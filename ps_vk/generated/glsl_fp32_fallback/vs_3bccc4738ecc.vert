#version 450
// VS_3bccc4738ecc  profile=vs_2_0  mode=fp32  bindless=0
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
layout(location = 6) out vec4 _out_l6;

const vec4 _def_c80 = vec4(15.1000004, 4.0, 1.0, 0.0);
const vec4 _def_c81 = vec4(10.0, 0.0, 1.0, 20.0);
const vec4 _def_c82 = vec4(-0.100000001, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c83 = vec4(0.0399999991, -0.899999976, 1.0, 9.99999975e-05);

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
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    r0.xyz = (_in_v0.xyx * _def_c81.xxy + _def_c81.yyz);
    r0.w = (_in_v2.z * _def_c80.x);
    r1.x = fract(r0.w);
    r1.y = (r0.w + (-(r1.x)));
    r1.x = (((-(r1.x)) < r1.x) ? float(1.0) : float(0.0));
    r0.w = ((r0.w < (-(r0.w))) ? float(1.0) : float(0.0));
    r0.w = (r0.w * r1.x + r1.y);
    r0.w = (r0.w * _def_c80.y);
    a0.x = int(floor(r0.w + 0.5));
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
    r0.xyz = ((-(r0.xyz)) + vs_c[74].xyz);
    r0.w = dot(r0.xyz, r0.xyz);
    r0.w = ps_rsq(r0.w);
    r1.x = dot(_in_v1.xyz, vs_c[clamp(0 + a0.x, 0, 255)].xyz);
    r1.y = dot(_in_v1.xyz, vs_c[clamp(1 + a0.x, 0, 255)].xyz);
    r1.z = dot(_in_v1.xyz, vs_c[clamp(2 + a0.x, 0, 255)].xyz);
    r1.w = dot(r0.xyz, r1.xyz);
    _out_l5.xyz = r0.xyz;
    r0.x = (r0.w * r1.w);
    r0.y = ps_rcp(r0.w);
    _out_l3.w = (r0.x * _def_c82.x + _def_c82.y);
    r0.y = (r0.y * _def_c82.z + _def_c82.w);
    r0.y = max(r0.y, _def_c80.w);
    r0.y = min(r0.y, _def_c80.z);
    r0.y = (r0.y * vs_c[76].y);
    _out_l5.w = (r0.y * _def_c83.x);
    r0.y = ((r0.x < _def_c80.w) ? float(1.0) : float(0.0));
    r0.x = max(r0.x, _def_c80.w);
    _out_l6.w = (r0.y * _def_c83.y + _def_c83.z);
    r0.y = dot(vs_c[69].xyz, r1.xyz);
    r0.y = max(r0.y, _def_c80.w);
    r0.y = min(r0.y, _def_c80.z);
    r0.yzw = (r0.yyy * vs_c[72].xyz);
    r1.w = dot(vs_c[68].xyz, r1.xyz);
    r1.w = max(r1.w, _def_c80.w);
    r1.w = min(r1.w, _def_c80.z);
    r0.yzw = (vs_c[71].xyz * r1.www + r0.yzw);
    r1.w = dot(vs_c[70].xyz, r1.xyz);
    _out_l6.xyz = r1.xyz;
    r1.x = max(r1.w, _def_c80.w);
    r1.x = min(r1.x, _def_c80.z);
    _out_l0.xyz = (vs_c[73].xyz * r1.xxx + r0.yzw);
    r0.x = min(r0.x, _def_c80.z);
    r0.x = (r0.x + _def_c83.w);
    r0.x = ps_log(r0.x);
    r0.xy = (r0.xx * vs_c[75].xz);
    r0.y = exp2(r0.y);
    r0.x = exp2(r0.x);
    r0.y = min(r0.y, vs_c[77].y);
    r0.y = (r0.y * vs_c[77].w);
    r1.xyz = vs_c[79].xyz;
    _out_l1.xyz = (r0.yyy * r1.xyz + vs_c[78].xyz);
    r0.x = min(r0.x, vs_c[77].x);
    r0.x = (r0.x * vs_c[77].z);
    _out_l1.w = (r0.x * vs_c[76].w + vs_c[76].z);
    _out_l0.w = _in_v2.w;
    _out_l3.xy = _in_v3.xy;
    _out_l3.z = _in_v2.x;
    _out_l4.w = _in_v0.w;
    gl_Position = _oPos;
}
