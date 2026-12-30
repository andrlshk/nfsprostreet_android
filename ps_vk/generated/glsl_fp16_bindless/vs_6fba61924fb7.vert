#version 450
// VS_6fba61924fb7  profile=vs_1_1  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[7]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 8) in vec4 _in_v3;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c7 = vec4(0.0, 0.159154937, 0.25, 0.5);
const vec4 _def_c8 = vec4(6.28318548, -3.14159274, -2.52398507e-07, 2.47609005e-05);
const vec4 _def_c9 = vec4(-0.00138883968, 0.0416666418, 1.0, 0.0);
const vec4 _def_c10 = vec4(0.5, -0.5, -0.0500000007, 0.0500000007);
const vec4 _def_c11 = vec4(1.0, 0.0, -5.0, 0.0);

float ps_rcp(float x) {
#if PS_VK_SAFE_MATH
    return (x == 0.0) ? 0.0 : (1.0 / x);
#else
    return 1.0 / x;
#endif
}

void main() {
    vec4 r0 = vec4(0.0);
    vec4 r1 = vec4(0.0);
    vec4 r2 = vec4(0.0);
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    vec4 r5 = vec4(0.0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    r0.xy = (_in_v3.zz * _def_c7.yy + _def_c7.zw);
    r1.xy = fract(r0.xy);
    r0.xy = (r1.xy * _def_c8.xx + _def_c8.yy);
    r0.xy = (r0.xy * r0.xy);
    r0.zw = (r0.xy * _def_c8.zz + _def_c8.ww);
    r0.zw = (r0.xy * r0.zw + _def_c9.xx);
    r0.zw = (r0.xy * r0.zw + _def_c9.yy);
    r0.zw = (r0.xy * r0.zw + (-(_def_c7.ww)));
    r0.xy = (r0.xy * r0.zw + _def_c9.zz);
    r0.z = ((-(r0.y)) + _def_c9.z);
    r1.xyz = (r0.zzz * vs_c[6].xyz);
    r2.x = (r1.x * vs_c[6].x + r0.y);
    r0.xzw = (r0.xxx * vs_c[6].xyz);
    r2.y = (r1.y * vs_c[6].x + (-(r0.w)));
    r2.z = (r1.z * vs_c[6].x + r0.z);
    r3.x = dot(vs_c[5].xyz, r2.xyz);
    r2.x = dot(vs_c[4].xyz, r2.xyz);
    r4.y = (r1.y * vs_c[6].y + r0.y);
    r5.z = (r1.z * vs_c[6].z + r0.y);
    r4.x = (r1.x * vs_c[6].y + r0.w);
    r4.z = (r1.z * vs_c[6].y + (-(r0.x)));
    r3.y = dot(vs_c[5].xyz, r4.xyz);
    r2.y = dot(vs_c[4].xyz, r4.xyz);
    r5.x = (r1.x * vs_c[6].z + (-(r0.z)));
    r5.y = (r1.y * vs_c[6].z + r0.x);
    r3.z = dot(vs_c[5].xyz, r5.xyz);
    r2.z = dot(vs_c[4].xyz, r5.xyz);
    r0.xyz = (r3.xyz + (-(vs_c[5].xyz)));
    r0.w = ((_def_c7.x < _in_v3.z) ? float(1.0) : float(0.0));
    r0.xyz = (r0.www * r0.xyz + vs_c[5].xyz);
    r0.xyz = (r0.xyz * _in_v3.yyy);
    r1.xyz = (r2.xyz + (-(vs_c[4].xyz)));
    r1.xyz = (r0.www * r1.xyz + vs_c[4].xyz);
    r0.xyz = (r1.xyz * _in_v3.xxx + r0.xyz);
    r0.xyz = (r0.xyz + _in_v0.xyz);
    r0.w = _in_v0.w;
    r1.x = dot(r0.xyzw, vs_c[0].xyzw);
    r1.y = dot(r0.xyzw, vs_c[1].xyzw);
    r1.w = dot(r0.xyzw, vs_c[3].xyzw);
    r1.z = dot(r0.xyzw, vs_c[2].xyzw);
    r0.x = ps_rcp(r1.w);
    _oPos = r1.xyzw;
    r0.y = (r1.z * r0.x);
    r0.xz = (r1.xy * r0.xx);
    _out_l4.xy = (r0.xz * _def_c10.xy + _def_c10.xx);
    r0.x = (r0.y * _def_c10.z + _def_c10.w);
    _out_l4.z = r0.y;
    r0.x = max(r0.x, _def_c7.x);
    _out_l4.w = min(r0.x, _def_c9.z);
    _out_l0 = _in_v1.xyzw;
    _out_l3 = (_in_v2.xyzx * _def_c11.xxxy + _def_c11.yyyz);
    gl_Position = _oPos;
}
