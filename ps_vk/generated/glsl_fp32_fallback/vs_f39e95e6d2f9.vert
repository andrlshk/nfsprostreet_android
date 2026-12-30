#version 450
// VS_f39e95e6d2f9  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[13]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 5) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;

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
vec4 ps_lit(vec4 s) {
    float pw = clamp(s.w, -127.9961, 127.9961);
    float z = (s.x >= 0.0 && s.y >= 0.0) ? ps_pow(max(s.y, 0.0), pw) : 0.0;
    return vec4(1.0, max(s.x, 0.0), z, 1.0);
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.x = dot(_in_v1.xyzw, _in_v1.xyzw);
    r0.x = ps_rsq(r0.x);
    r0.xyz = (r0.xxx * _in_v1.xyz);
    r1.xyz = ((-(_in_v0.xyz)) + vs_c[12].xyz);
    vec3 _nrm_s_8 = r1.xyz;
    vec4 _nrm_v_8 = r1.xyzw * ps_rsq(dot(_nrm_s_8, _nrm_s_8));
    r2.xyz = _nrm_v_8.xyz;
    r0.w = dot(r0.xyz, r2.xyz);
    r0.w = (r0.w + r0.w);
    r0.xyz = (r2.xyz * (-(r0.www)) + r0.xyz);
    r1.xyz = (r0.yyy * vs_c[9].xzy);
    r0.xyw = (vs_c[8].xzy * r0.xxx + r1.xyz);
    _out_l4.xyz = (vs_c[10].xzy * r0.zzz + r0.xyw);
    _out_l6.x = dot(vs_c[4].xyzw, _in_v0.xyzw);
    _out_l6.y = dot(vs_c[5].xyzw, _in_v0.xyzw);
    _out_l6.z = dot(vs_c[6].xyzw, _in_v0.xyzw);
    _out_l6.w = dot(vs_c[7].xyzw, _in_v0.xyzw);
    r0.x = _in_v2.x;
    r0.y = vs_c[11].x;
    r0 = ps_lit(r0.xxyy);
    r0.x = r0.z;
    r1.x = _in_v2.y;
    r1.y = vs_c[11].x;
    r1 = ps_lit(r1.xxyy);
    r0.y = r1.z;
    r1.x = _in_v2.z;
    r1.y = vs_c[11].x;
    r1 = ps_lit(r1.xxyy);
    r0.z = r1.z;
    _out_l0.xyz = (r0.xyz * vs_c[11].yyy);
    _out_l0.w = _in_v2.w;
    _out_l3 = _in_v3.xyxy;
    _out_l5.xyz = _in_v1.xyz;
    gl_Position = _oPos;
}
