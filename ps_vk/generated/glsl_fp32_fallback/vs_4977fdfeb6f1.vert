#version 450
// VS_4977fdfeb6f1  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[17]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;

const vec4 _def_c17 = vec4(0.0176999997, 0.0, 1.0, 0.5);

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
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.x = dot(_in_v0.xyz, vs_c[8].xyz);
    r0.y = dot(_in_v0.xyz, vs_c[9].xyz);
    r1.xz = _def_c17.xz;
    _out_l3.xy = (r0.xy * r1.xx + vs_c[11].xy);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[15].x);
    _oPos.z = r0.x;
    r0.x = (r0.y * vs_c[15].y);
    r0.x = max(r0.x, _def_c17.y);
    r0.x = min(r0.x, _def_c17.z);
    r0.x = ((-(r0.x)) + _def_c17.z);
    r1.x = ps_pow(r0.x, vs_c[15].w);
    r0.x = (r1.x * vs_c[15].z);
    _out_l3.w = (r0.x * (-(vs_c[16].x)) + r1.z);
    _out_l8.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    _out_l8.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    _out_l8.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    _out_l8.w = dot(_in_v0.xyzw, vs_c[7].xyzw);
    r0.xyz = ((-(_in_v0.xyz)) + vs_c[14].xyz);
    r1.x = dot(r0.xyz, vs_c[8].xyz);
    r1.y = dot(r0.xyz, vs_c[9].xyz);
    r1.z = dot(r0.xyz, vs_c[10].xyz);
    r0.x = dot(r1.xyz, r1.xyz);
    r0.x = ps_rsq(r0.x);
    r0.xyz = (r1.xyz * r0.xxx + vs_c[12].xyz);
    _out_l4.xyz = r1.xyz;
    _out_l7.xyz = (r0.xyz * _def_c17.www);
    _out_l3.z = _in_v1.w;
    _out_l5.xyz = vs_c[12].xyz;
    _out_l6.xy = vs_c[13].xy;
    gl_Position = _oPos;
}
