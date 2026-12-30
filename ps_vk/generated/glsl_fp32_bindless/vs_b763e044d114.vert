#version 450
// VS_b763e044d114  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[19]; };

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
layout(location = 9) out vec4 _out_l9;

const vec4 _def_c19 = vec4(10.0, 0.0, 1.0, 0.0399999991);
const vec4 _def_c20 = vec4(-0.100000001, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c21 = vec4(-0.75, 1.0, 83.3000031, 0.0);
const vec4 _def_c22 = vec4(0.212500006, 0.715399981, 0.0720999986, 0.0);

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l9 = vec4(0.0);
    r0 = (_in_v0.xyzx * _def_c19.xxxy + _def_c19.yyyz);
    _oPos.x = dot(r0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[3].xyzw);
    r0.x = _def_c19.x;
    r0.xyz = (_in_v0.xyz * (-(r0.xxx)) + vs_c[11].xyz);
    r0.w = dot(r0.xyz, r0.xyz);
    r0.w = ps_rsq(r0.w);
    r1.x = dot(r0.xyz, _in_v1.xyz);
    _out_l5.xyz = r0.xyz;
    r0.x = (r0.w * r1.x);
    r0.y = ps_rcp(r0.w);
    _out_l3.w = (r0.x * _def_c20.x + _def_c20.y);
    r0.y = (r0.y * _def_c20.z + _def_c20.w);
    r0.y = max(r0.y, _def_c19.y);
    r0.y = min(r0.y, _def_c19.z);
    r0.y = (r0.y * vs_c[13].y);
    _out_l5.w = (r0.y * _def_c19.w);
    r0.y = ((r0.x < _def_c19.y) ? float(1.0) : float(0.0));
    r0.x = max(r0.x, _def_c19.y);
    _out_l6.w = (r0.y * _def_c21.x + _def_c21.y);
    r0.y = dot(vs_c[5].xyz, _in_v1.xyz);
    r0.y = max(r0.y, _def_c19.y);
    r0.y = min(r0.y, _def_c19.z);
    r0.yzw = (r0.yyy * vs_c[8].xyz);
    r1.x = dot(vs_c[4].xyz, _in_v1.xyz);
    r1.x = max(r1.x, _def_c19.y);
    r1.x = min(r1.x, _def_c19.z);
    r0.yzw = (vs_c[7].xyz * r1.xxx + r0.yzw);
    r1.x = dot(vs_c[6].xyz, _in_v1.xyz);
    r1.x = max(r1.x, _def_c19.y);
    r1.x = min(r1.x, _def_c19.z);
    r0.yzw = (vs_c[9].xyz * r1.xxx + r0.yzw);
    r0.x = min(r0.x, _def_c19.z);
    r0.x = ps_log(r0.x);
    r1.xy = (r0.xx * vs_c[12].xz);
    r0.x = exp2(r1.x);
    r1.x = exp2(r1.y);
    r0.x = min(r0.x, vs_c[14].x);
    r0.x = (r0.x * vs_c[14].z);
    r2 = vs_c[16].xyzw;
    r2 = (r0.xxxx * r2.xyzw + vs_c[15].xyzw);
    r0.x = (r0.x * vs_c[13].w);
    _out_l0.xyz = (r0.yzw * r2.xyz);
    r0.y = dot(_def_c22.xyz, r0.yzw);
    _out_l0.w = r2.w;
    r0.z = min(r1.x, vs_c[14].y);
    r0.z = (r0.z * vs_c[14].w);
    r1.xyz = vs_c[18].xyz;
    _out_l1.xyz = (r0.zzz * r1.xyz + vs_c[17].xyz);
    _out_l1.w = (r0.x * r0.y + vs_c[13].z);
    _out_l3.z = _in_v2.x;
    r0.xy = (_in_v3.xy + vs_c[10].xy);
    _out_l3.xy = r0.xy;
    _out_l9.x = r0.y;
    _out_l4 = (_in_v0.xyzx * _def_c21.zzzw + _def_c21.wwwy);
    _out_l6.xyz = _in_v1.xyz;
    gl_Position = _oPos;
}
