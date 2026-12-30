#version 450
// VS_514c00883d65  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[17]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 4) in vec4 _in_v7;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 8) in vec4 _in_v4;
layout(location = 9) in vec4 _in_v5;
layout(location = 10) in vec4 _in_v6;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;

const vec4 _def_c17 = vec4(0.00392156886, 2.20000005, 0.0, 1.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}
float ps_pow(float b, float e) {
    float ab = abs(b);
#if PS_VK_SAFE_MATH
    if (ab == 0.0) return (e == 0.0) ? 1.0 : 0.0;
#endif
    return pow(ab, e);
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
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.xyz = ((-(_in_v0.xyz)) + vs_c[13].xyz);
    r1.xyz = (r0.yyy * vs_c[9].xyz);
    r0.xyw = (vs_c[8].xyz * r0.xxx + r1.xyz);
    _out_l5.xyz = (vs_c[10].xyz * r0.zzz + r0.xyw);
    r0.x = dot(vs_c[11].xyzw, _in_v5.xyzw);
    r0.x = (r0.x + vs_c[14].x);
    r0.y = dot(vs_c[12].xyzw, _in_v6.xyzw);
    r0.x = (r0.x + r0.y);
    r0.x = (r0.x * _def_c17.x);
    r0.x = ps_log(r0.x);
    r0.x = (r0.x * _def_c17.y);
    _out_l0.x = exp2(r0.x);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[15].x);
    _oPos.z = r0.x;
    r0.x = (r0.y * vs_c[15].y);
    r0.x = max(r0.x, _def_c17.z);
    r0.x = min(r0.x, _def_c17.w);
    r0.x = ((-(r0.x)) + _def_c17.w);
    r1.x = ps_pow(r0.x, vs_c[15].w);
    r0.x = (r1.x * vs_c[15].z);
    r0.w = _def_c17.w;
    _out_l0.z = (r0.x * (-(vs_c[16].x)) + r0.w);
    _out_l7.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    r0.z = dot(_in_v0.xyzw, vs_c[7].xyzw);
    r0.w = ps_rcp(r0.z);
    r0.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    r0.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    r1.xy = (r0.ww * r0.xy);
    _out_l7.xyw = r0.xyz;
    r0.xy = (r1.xy * r1.xy);
    r0.xy = (r0.xy * (-(r0.xy)) + _def_c17.ww);
    r0.xy = max(r0.xy, _def_c17.zz);
    _out_l5.w = (r0.x * (-(r0.y)) + _def_c17.w);
    _out_l0.y = _in_v2.w;
    _out_l3.xy = _in_v3.xy;
    _out_l3.zw = _in_v4.xy;
    _out_l4.xyz = _in_v1.xyz;
    _out_l6 = _in_v7.xyzw;
    gl_Position = _oPos;
}
