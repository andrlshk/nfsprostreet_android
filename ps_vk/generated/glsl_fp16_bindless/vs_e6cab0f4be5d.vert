#version 450
// VS_e6cab0f4be5d  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[13]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c13 = vec4(0.100000001, 1.125, 0.0, 1.0);
const vec4 _def_c14 = vec4(0.800000012, 0.300000012, 1.51457334, 0.200000003);
const vec4 _def_c15 = vec4(0.833333313, 0.0, 0.0, 0.0);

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
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[9].x);
    _oPos.z = r0.x;
    r0.x = (r0.y * vs_c[9].y);
    r0.x = max(r0.x, _def_c13.z);
    r0.x = min(r0.x, _def_c13.w);
    r0.x = ((-(r0.x)) + _def_c13.w);
    r1.x = ps_pow(r0.x, vs_c[9].w);
    r0.x = (r1.x * vs_c[9].z);
    r0.w = _def_c13.w;
    _out_l3.w = (r0.x * (-(vs_c[10].x)) + r0.w);
    vec3 _nrm_s_14 = _in_v0.xyz;
    vec4 _nrm_v_14 = _in_v0.xyzw * ps_rsq(dot(_nrm_s_14, _nrm_s_14));
    r0.xyz = _nrm_v_14.xyz;
    r1.xyz = (r0.yyy * vs_c[5].xyz);
    r0.xyw = (vs_c[4].xyz * r0.xxx + r1.xyz);
    r0.xyz = (vs_c[6].xyz * r0.zzz + r0.xyw);
    r0.x = dot(r0.xyz, vs_c[7].xyz);
    r0.x = max(r0.x, _def_c13.z);
    r0.x = min(r0.x, _def_c13.w);
    r0.x = (r0.x * _def_c14.x + _def_c14.y);
    r1.x = ps_pow(r0.x, _def_c14.z);
    r0.x = (r1.x + _def_c14.w);
    r0.x = (r0.x * _def_c15.x);
    r1.xyz = vs_c[11].xyz;
    r0.xyz = (r1.xyz * r0.xxx + vs_c[12].xyz);
    r0.w = (_in_v1.y + _def_c13.x);
    r1.x = ps_pow(r0.w, _def_c13.y);
    _out_l4.xyz = (r0.xyz * r1.xxx + vs_c[8].xyz);
    _out_l3.z = r1.x;
    _out_l3.xy = _in_v2.xy;
    gl_Position = _oPos;
}
