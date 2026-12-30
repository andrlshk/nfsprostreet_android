#version 450
// VS_57eb9d529a01  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[7]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v3;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c7 = vec4(0.0, 1.0, 0.0, 0.0);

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
    vec3 _nrm_s_3 = _in_v3.xyz;
    vec4 _nrm_v_3 = _in_v3.xyzw * ps_rsq(dot(_nrm_s_3, _nrm_s_3));
    r0.xyz = _nrm_v_3.xyz;
    _out_l3.z = dot(r0.xyz, vs_c[4].xyz);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[5].x);
    _oPos.z = r0.x;
    r0.x = (r0.y * vs_c[5].y);
    r0.x = max(r0.x, _def_c7.x);
    r0.x = min(r0.x, _def_c7.y);
    r0.x = ((-(r0.x)) + _def_c7.y);
    r1.x = ps_pow(r0.x, vs_c[5].w);
    r0.x = (r1.x * vs_c[5].z);
    r0.y = _def_c7.y;
    _out_l4.x = (r0.x * (-(vs_c[6].x)) + r0.y);
    _out_l3.xy = _in_v2.xy;
    _out_l3.w = _in_v1.y;
    gl_Position = _oPos;
}
