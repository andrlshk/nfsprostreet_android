#version 450
// VS_8b7fbf99c202  profile=vs_1_1  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[10]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 8) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

const vec4 _def_c10 = vec4(0.100000001, 0.0, 10.0, 1.0);
const vec4 _def_c11 = vec4(0.5, -1000.0, 1000.0, -5.0);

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

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    r0.x = (((-(_in_v3.y)) < _in_v3.y) ? float(1.0) : float(0.0));
    r0.y = ((_in_v3.y < (-(_in_v3.y))) ? float(1.0) : float(0.0));
    r0.x = (r0.x + (-(r0.y)));
    r0.yz = max((-(_in_v3.xy)), _in_v3.xy);
    r0.y = min(r0.z, r0.y);
    r1.xyz = (r0.yyy * _def_c10.xxx);
    r1.w = _def_c10.y;
    r1 = (r1.xyzw + _in_v0.xyzw);
    r0.y = dot(r1.xyzw, vs_c[0].xyzw);
    r0.z = dot(r1.xyzw, vs_c[1].xyzw);
    r1.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    r1.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    r0.yz = (r0.yz + (-(r1.xy)));
    r0.yz = (r0.yz * r0.yz);
    r0.y = (r0.z + r0.y);
    r0.y = ps_rsq(r0.y);
    r0.y = ps_rcp(r0.y);
    r1.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    r0.z = ps_rcp(r1.w);
    r1.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r2.xyz = (r1.xyz * r0.zzz);
    r3.w = dot(_in_v0.xyzw, vs_c[7].xyzw);
    r0.z = ps_rcp(r3.w);
    r3.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    r3.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    r3.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    r2.xyz = (r3.xyz * r0.zzz + (-(r2.xyz)));
    r0.z = dot(r2.xyz, r2.xyz);
    r0.z = ps_rsq(r0.z);
    r2.xy = (r2.xy * r0.zz);
    r0.z = ps_rcp(r0.z);
    r2.z = (-(r2.y));
    r0.yw = (r0.yy * r2.zx);
    r1 = (r1.xyzw + (-(r3.xyzw)));
    r2.xyz = vec3(lessThan(_def_c10.yyy, _in_v3.wxy));
    r1 = (r2.yyyy * r1.xyzw + r3.xyzw);
    r1.xy = (r0.xx * r0.yw + r1.xy);
    r1 = (r1.xyzw + _def_c11.yyyy);
    _oPos = (r2.xxxx * r1.xyzw + _def_c11.zzzz);
    r0.x = (r2.y * _def_c11.x + _def_c11.x);
    r1 = (_in_v1.xyzw * r0.xxxx + (-(_in_v1.xyzw)));
    _out_l0 = (r2.xxxx * r1.xyzw + _in_v1.xyzw);
    r0.x = (r0.z * _def_c10.z);
    r0.x = max(r0.x, _def_c10.y);
    r0.x = min(r0.x, _def_c10.w);
    r0.x = (r2.y * (-(r0.x)) + r0.x);
    r1.x = vs_c[9].x;
    r0.y = (r2.z * r1.x + vs_c[8].w);
    r0.z = ((-(r2.y)) + _def_c10.w);
    r0.xyz = (r0.xyz + (-(_in_v2.xyz)));
    _out_l3.xyz = (r2.xxx * r0.xyz + _in_v2.xyz);
    _out_l3.w = _def_c11.w;
    gl_Position = _oPos;
}
