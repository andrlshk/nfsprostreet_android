#version 450
// VS_a3b4090fe888  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 5) in vec4 _in_v2;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c75 = vec4(15.1000004, 4.0, 1.0, 0.0);
const vec4 _def_c76 = vec4(10.0, 0.0, 1.0, 0.0);

float ps_rsq(float x) {
    float ax = abs(x);
#if PS_VK_SAFE_MATH
    return (ax == 0.0) ? 0.0 : inversesqrt(ax);
#else
    return inversesqrt(ax);
#endif
}
ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    r0.x = (_in_v2.z * _def_c75.x);
    r0.y = fract(r0.x);
    r0.z = (r0.x + (-(r0.y)));
    r0.y = (((-(r0.y)) < r0.y) ? float(1.0) : float(0.0));
    r0.x = ((r0.x < (-(r0.x))) ? float(1.0) : float(0.0));
    r0.x = (r0.x * r0.y + r0.z);
    r0.x = (r0.x * _def_c75.y);
    a0.x = int(floor(r0.x + 0.5));
    r0.zw = _def_c75.zw;
    r0.xyz = (vs_c[clamp(3 + a0.x, 0, 255)].xyx * r0.zzw + r0.wwz);
    r1.xyz = (_in_v0.xyx * _def_c76.xxy + _def_c76.yyz);
    r0.w = dot(r1.xyz, r0.xyz);
    r1 = (_in_v0.xyzx * _def_c76.xxxy + _def_c76.yyyz);
    r0.x = dot(r1.xyzw, vs_c[clamp(0 + a0.x, 0, 255)].xyzw);
    r0.y = dot(r1.xyzw, vs_c[clamp(1 + a0.x, 0, 255)].xyzw);
    r0.z = dot(r1.xyzw, vs_c[clamp(2 + a0.x, 0, 255)].xyzw);
    _oPos.x = dot(r0.xyzw, vs_c[64].xyzw);
    _oPos.y = dot(r0.xyzw, vs_c[65].xyzw);
    _oPos.z = dot(r0.xyzw, vs_c[66].xyzw);
    _oPos.w = dot(r0.xyzw, vs_c[67].xyzw);
    r0.xyz = ((-(_in_v0.xyz)) + vs_c[71].xyz);
    vec3 _nrm_s_21 = r0.xyz;
    vec4 _nrm_v_21 = r0.xyzw * ps_rsq(dot(_nrm_s_21, _nrm_s_21));
    r1.xyz = _nrm_v_21.xyz;
    r0.x = dot((-(r1.xyz)), _in_v1.xyz);
    r0.x = (r0.x + r0.x);
    r0.xyz = (_in_v1.xyz * (-(r0.xxx)) + (-(r1.xyz)));
    r0.w = dot(r1.xyz, _in_v1.xyz);
    _out_l3.x = dot(r0.xyz, vs_c[68].xyz);
    _out_l3.y = dot(r0.xyz, vs_c[69].xyz);
    _out_l3.z = dot(r0.xyz, vs_c[70].xyz);
    r0.x = max(r0.w, _def_c75.w);
    _out_l3.w = r0.w;
    r0.x = min(r0.x, _def_c75.z);
    r0.x = min(r0.x, vs_c[74].y);
    r0.x = (r0.x * vs_c[74].w);
    r1.xyz = vs_c[73].xyz;
    _out_l0.xyz = (r0.xxx * r1.xyz + vs_c[72].xyz);
    _out_l0.w = _def_c75.w;
    gl_Position = _oPos;
}
