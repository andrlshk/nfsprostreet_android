#version 450
// VS_351b10d2fa16  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v2;
layout(location = 7) in vec4 _in_v1;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c246 = vec4(60.0, 0.5, 4.0, 0.200000003);
const vec4 _def_c247 = vec4(0.833333313, 1.0, 0.0, 0.0);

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
ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    r0.x = (_in_v2.w * _def_c246.x + _def_c246.y);
    r0.y = fract(r0.x);
    r0.z = (r0.x + (-(r0.y)));
    r0.y = (((-(r0.y)) < r0.y) ? float(1.0) : float(0.0));
    r0.x = ((r0.x < (-(r0.x))) ? float(1.0) : float(0.0));
    r0.x = (r0.x * r0.y + r0.z);
    r0.x = (r0.x * _def_c246.z);
    a0.x = int(floor(r0.x + 0.5));
    r0.w = vs_c[clamp(3 + a0.x, 0, 255)].x;
    r0.x = vs_c[clamp(0 + a0.x, 0, 255)].x;
    r0.y = vs_c[clamp(1 + a0.x, 0, 255)].x;
    r0.z = vs_c[clamp(2 + a0.x, 0, 255)].x;
    r1.x = dot(_in_v0.xyzw, r0.xyzw);
    r0.x = dot(_in_v2.xyz, r0.xyz);
    r2.w = vs_c[clamp(3 + a0.x, 0, 255)].y;
    r2.x = vs_c[clamp(0 + a0.x, 0, 255)].y;
    r2.y = vs_c[clamp(1 + a0.x, 0, 255)].y;
    r2.z = vs_c[clamp(2 + a0.x, 0, 255)].y;
    r1.y = dot(_in_v0.xyzw, r2.xyzw);
    r0.y = dot(_in_v2.xyz, r2.xyz);
    r2.w = vs_c[clamp(3 + a0.x, 0, 255)].z;
    r2.x = vs_c[clamp(0 + a0.x, 0, 255)].z;
    r2.y = vs_c[clamp(1 + a0.x, 0, 255)].z;
    r2.z = vs_c[clamp(2 + a0.x, 0, 255)].z;
    r1.z = dot(_in_v0.xyzw, r2.xyzw);
    r0.z = dot(_in_v2.xyz, r2.xyz);
    r1.w = _in_v0.w;
    _oPos.x = dot(r1.xyzw, vs_c[240].xyzw);
    _oPos.y = dot(r1.xyzw, vs_c[241].xyzw);
    vec3 _nrm_s_29 = r0.xyz;
    vec4 _nrm_v_29 = r0.xyzw * ps_rsq(dot(_nrm_s_29, _nrm_s_29));
    r2.xyz = _nrm_v_29.xyz;
    r0 = ((-(r1.xyzw)) + vs_c[245].xyzw);
    r0.w = dot(r0.xyzw, r0.xyzw);
    r0.w = ps_rsq(r0.w);
    r0.xyz = (r0.xyz * r0.www);
    r0.x = dot(r2.xyz, r0.xyz);
    r0.x = (r0.x + _def_c246.w);
    r0.y = (r0.x * _def_c247.x + _def_c247.y);
    r0.x = (r0.x * _def_c247.x);
    r0.y = max(r0.y, _def_c247.z);
    r0.y = min(r0.y, _def_c247.y);
    r0.y = (r0.y * _def_c246.y + _def_c246.y);
    r0.x = max(r0.x, _def_c247.z);
    r0.xzw = (r0.xxx * vs_c[244].xyz);
    r0.xyz = (r0.yyy * _def_c246.yyy + r0.xzw);
    r2.x = vs_c[clamp(0 + a0.x, 0, 255)].w;
    r2.y = vs_c[clamp(1 + a0.x, 0, 255)].w;
    r2.z = vs_c[clamp(2 + a0.x, 0, 255)].w;
    _out_l0.w = vs_c[clamp(3 + a0.x, 0, 255)].w;
    r0.xyz = (r0.xyz * r2.xyz);
    r0.xyz = max(r0.xyz, _def_c247.zzz);
    _out_l0.xyz = min(r0.xyz, _def_c247.yyy);
    r0.y = dot(r1.xyzw, vs_c[243].xyzw);
    r0.x = dot(r1.xyzw, vs_c[242].xyzw);
    r0.z = ps_rcp(r0.y);
    _oPos.zw = r0.xy;
    r0.x = (r0.x * r0.z);
    r0.x = max(r0.x, _def_c247.z);
    _out_l3.z = min(r0.x, _def_c247.y);
    _out_l3.xy = _in_v1.xy;
    gl_Position = _oPos;
}
