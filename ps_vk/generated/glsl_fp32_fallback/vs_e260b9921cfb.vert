#version 450
// VS_e260b9921cfb  profile=vs_3_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[256]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 1) in vec4 _in_v2;
layout(location = 2) in vec4 _in_v3;
layout(location = 7) in vec4 _in_v1;
layout(location = 8) in vec4 _in_v4;
layout(location = 9) in vec4 _in_v5;
layout(location = 10) in vec4 _in_v6;
layout(location = 11) in vec4 _in_v7;
layout(location = 12) in vec4 _in_v8;
layout(location = 13) in vec4 _in_v9;
layout(location = 14) in vec4 _in_v10;
layout(location = 15) in vec4 _in_v11;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;

const vec4 _def_c120 = vec4(0.0, 4.0, 1.0, 0.0);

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
    vec4 r3 = vec4(0.0);
    vec4 r4 = vec4(0.0);
    ivec4 a0 = ivec4(0);
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    r0.x = dot(vs_c[64].xyzw, _in_v4.xyzw);
    r0.y = dot(vs_c[65].xyzw, _in_v5.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[66].xyzw, _in_v6.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[67].xyzw, _in_v7.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[68].xyzw, _in_v8.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[69].xyzw, _in_v9.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[70].xyzw, _in_v10.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[71].xyzw, _in_v11.xyzw);
    r0.x = (r0.x + r0.y);
    r1.x = dot(vs_c[72].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[73].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[74].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[75].xyzw, _in_v7.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[76].xyzw, _in_v8.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[77].xyzw, _in_v9.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[78].xyzw, _in_v10.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[79].xyzw, _in_v11.xyzw);
    r0.y = (r1.x + r1.y);
    r1.x = dot(vs_c[80].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[81].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[82].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[83].xyzw, _in_v7.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[84].xyzw, _in_v8.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[85].xyzw, _in_v9.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[86].xyzw, _in_v10.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[87].xyzw, _in_v11.xyzw);
    r0.z = (r1.x + r1.y);
    r1.xyz = fract(_in_v3.xyz);
    r1.xyz = ((-(r1.xyz)) + _in_v3.xyz);
    r1.xyz = (r1.xyz * _def_c120.yyy);
    a0.xyz = ivec3(floor(r1.xyz + 0.5));
    r1 = (vs_c[clamp(3 + a0.y, 0, 255)].xyzw * _in_v2.yyyy);
    r1 = (vs_c[clamp(3 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r1.xyzw);
    r1 = (vs_c[clamp(3 + a0.z, 0, 255)].xyzw * _in_v2.zzzz + r1.xyzw);
    r0.w = _def_c120.z;
    r1.w = dot(r0.xyzw, r1.xyzw);
    r2 = (vs_c[clamp(0 + a0.y, 0, 255)].xyzw * _in_v2.yyyy);
    r2 = (vs_c[clamp(0 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r2.xyzw);
    r2 = (vs_c[clamp(0 + a0.z, 0, 255)].xyzw * _in_v2.zzzz + r2.xyzw);
    r1.x = dot(r0.xyzw, r2.xyzw);
    r3 = (vs_c[clamp(1 + a0.y, 0, 255)].xyzw * _in_v2.yyyy);
    r3 = (vs_c[clamp(1 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r3.xyzw);
    r3 = (vs_c[clamp(1 + a0.z, 0, 255)].xyzw * _in_v2.zzzz + r3.xyzw);
    r1.y = dot(r0.xyzw, r3.xyzw);
    r4 = (vs_c[clamp(2 + a0.y, 0, 255)].xyzw * _in_v2.yyyy);
    r4 = (vs_c[clamp(2 + a0.x, 0, 255)].xyzw * _in_v2.xxxx + r4.xyzw);
    r4 = (vs_c[clamp(2 + a0.z, 0, 255)].xyzw * _in_v2.zzzz + r4.xyzw);
    r1.z = dot(r0.xyzw, r4.xyzw);
    _oPos.x = dot(r1.xyzw, vs_c[112].xyzw);
    _oPos.y = dot(r1.xyzw, vs_c[113].xyzw);
    _oPos.z = dot(r1.xyzw, vs_c[114].xyzw);
    _oPos.w = dot(r1.xyzw, vs_c[115].xyzw);
    r0.x = dot(vs_c[88].xyzw, _in_v4.xyzw);
    r0.y = dot(vs_c[89].xyzw, _in_v5.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[90].xyzw, _in_v6.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[91].xyzw, _in_v7.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[92].xyzw, _in_v8.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[93].xyzw, _in_v9.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[94].xyzw, _in_v10.xyzw);
    r0.x = (r0.x + r0.y);
    r0.y = dot(vs_c[95].xyzw, _in_v11.xyzw);
    r0.x = (r0.x + r0.y);
    r1.x = dot(vs_c[96].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[97].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[98].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[99].xyzw, _in_v7.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[100].xyzw, _in_v8.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[101].xyzw, _in_v9.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[102].xyzw, _in_v10.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[103].xyzw, _in_v11.xyzw);
    r0.y = (r1.x + r1.y);
    r1.x = dot(vs_c[104].xyzw, _in_v4.xyzw);
    r1.y = dot(vs_c[105].xyzw, _in_v5.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[106].xyzw, _in_v6.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[107].xyzw, _in_v7.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[108].xyzw, _in_v8.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[109].xyzw, _in_v9.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[110].xyzw, _in_v10.xyzw);
    r1.x = (r1.x + r1.y);
    r1.y = dot(vs_c[111].xyzw, _in_v11.xyzw);
    r0.z = (r1.x + r1.y);
    r0.w = _def_c120.x;
    vec3 _nrm_s_116 = r0.xyz;
    vec4 _nrm_v_116 = r0.xyzw * ps_rsq(dot(_nrm_s_116, _nrm_s_116));
    r1 = _nrm_v_116.xyzw;
    r0.x = dot(r1.xyzw, r2.xyzw);
    r0.y = dot(r1.xyzw, r3.xyzw);
    r0.z = dot(r1.xyzw, r4.xyzw);
    r1.xyz = (vs_c[116].xyz + (-(_in_v0.xyz)));
    vec3 _nrm_s_121 = r1.xyz;
    vec4 _nrm_v_121 = r1.xyzw * ps_rsq(dot(_nrm_s_121, _nrm_s_121));
    r2.xyz = _nrm_v_121.xyz;
    r0.w = dot(r2.xyz, r0.xyz);
    r1.x = (r0.w + r0.w);
    r0.w = clamp(r0.w, float(0.0), float(1.0));
    r1.xyz = (r0.xyz * (-(r1.xxx)) + r2.xyz);
    _out_l6.xyz = r0.xyz;
    _out_l4.xyz = (-(r1.xyz));
    r0.x = min(r0.w, vs_c[119].x);
    r0.x = (r0.x * vs_c[119].z);
    r1 = vs_c[118].xyzw;
    _out_l5 = (r0.xxxx * r1.xyzw + vs_c[117].xyzw);
    _out_l3.xy = _in_v1.xy;
    _out_l4.w = _def_c120.x;
    gl_Position = _oPos;
}
