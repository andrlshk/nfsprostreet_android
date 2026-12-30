#version 450
// VS_21cb96aa10d6  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[11]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c11 = vec4(10.0, 0.0, 1.0, 0.0);

float ps_rsq(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? 0.0 : inversesqrt(ax);
#else
    return inversesqrt(ax);
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    r0 = (_in_v0.xyzx * _def_c11.xxxy + _def_c11.yyyz);
    _oPos.x = dot(r0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[3].xyzw);
    r0.xyz = ((-(_in_v0.xyz)) + vs_c[7].xyz);
    vec3 _nrm_s_6 = r0.xyz;
    vec4 _nrm_v_6 = r0.xyzw * ps_rsq(dot(_nrm_s_6, _nrm_s_6));
    r1.xyz = _nrm_v_6.xyz;
    r0.x = dot((-(r1.xyz)), _in_v1.xyz);
    r0.x = (r0.x + r0.x);
    r0.xyz = (_in_v1.xyz * (-(r0.xxx)) + (-(r1.xyz)));
    r0.w = dot(r1.xyz, _in_v1.xyz);
    _out_l3.x = dot(r0.xyz, vs_c[4].xyz);
    _out_l3.y = dot(r0.xyz, vs_c[5].xyz);
    _out_l3.z = dot(r0.xyz, vs_c[6].xyz);
    r0.x = max(r0.w, _def_c11.y);
    _out_l3.w = r0.w;
    r0.x = min(r0.x, _def_c11.z);
    r0.x = min(r0.x, vs_c[10].y);
    r0.x = (r0.x * vs_c[10].w);
    r1.xyz = vs_c[9].xyz;
    _out_l0.xyz = (r0.xxx * r1.xyz + vs_c[8].xyz);
    _out_l0.w = _def_c11.y;
    gl_Position = _oPos;
}
