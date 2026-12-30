#version 450
// VS_0684924292bc  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[16]; };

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

const vec4 _def_c16 = vec4(-0.100000001, -0.600000024, -0.25, 1.20000005);
const vec4 _def_c17 = vec4(-0.899999976, 1.0, 9.99999975e-05, 200.0);
const vec4 _def_c18 = vec4(10.0, 0.0, 1.0, 0.0399999991);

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l1 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    r0 = (_in_v0.xyzx * _def_c18.xxxy + _def_c18.yyyz);
    _oPos.x = dot(r0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[3].xyzw);
    r0.x = _def_c18.x;
    r0.xyz = (_in_v0.xyz * (-(r0.xxx)) + vs_c[10].xyz);
    r0.w = dot(r0.xyz, r0.xyz);
    r0.w = ps_rsq(r0.w);
    r1.x = dot(r0.xyz, _in_v1.xyz);
    _out_l5.xyz = r0.xyz;
    r0.x = (r0.w * r1.x);
    r0.y = ps_rcp(r0.w);
    _out_l3.w = (r0.x * _def_c16.x + _def_c16.y);
    r0.y = (r0.y * _def_c16.z + _def_c16.w);
    r0.y = max(r0.y, _def_c18.y);
    r0.y = min(r0.y, _def_c18.z);
    r0.y = (r0.y * vs_c[12].y);
    _out_l5.w = (r0.y * _def_c18.w);
    r0.y = ((r0.x < _def_c18.y) ? float(1.0) : float(0.0));
    r0.x = max(r0.x, _def_c18.y);
    _out_l6.w = (r0.y * _def_c17.x + _def_c17.y);
    r0.y = dot(vs_c[5].xyz, _in_v1.xyz);
    r0.y = max(r0.y, _def_c18.y);
    r0.y = min(r0.y, _def_c18.z);
    r0.yzw = (r0.yyy * vs_c[8].xyz);
    r1.x = dot(vs_c[4].xyz, _in_v1.xyz);
    r1.x = max(r1.x, _def_c18.y);
    r1.x = min(r1.x, _def_c18.z);
    r0.yzw = (vs_c[7].xyz * r1.xxx + r0.yzw);
    r1.x = dot(vs_c[6].xyz, _in_v1.xyz);
    r1.x = max(r1.x, _def_c18.y);
    r1.x = min(r1.x, _def_c18.z);
    _out_l0.xyz = (vs_c[9].xyz * r1.xxx + r0.yzw);
    r0.x = min(r0.x, _def_c18.z);
    r0.x = (r0.x + _def_c17.z);
    r0.x = ps_log(r0.x);
    r0.xy = (r0.xx * vs_c[11].xz);
    r0.y = exp2(r0.y);
    r0.x = exp2(r0.x);
    r0.y = min(r0.y, vs_c[13].y);
    r0.y = (r0.y * vs_c[13].w);
    r1.xyz = vs_c[15].xyz;
    _out_l1.xyz = (r0.yyy * r1.xyz + vs_c[14].xyz);
    r0.x = min(r0.x, vs_c[13].x);
    r0.x = (r0.x * vs_c[13].z);
    _out_l1.w = (r0.x * vs_c[12].w + vs_c[12].z);
    _out_l0.w = _in_v2.w;
    _out_l3.xy = _in_v3.xy;
    _out_l3.z = _in_v2.x;
    _out_l4 = (_in_v0.xyzw * _def_c17.wwwy);
    _out_l6.xyz = _in_v1.xyz;
    gl_Position = _oPos;
}
