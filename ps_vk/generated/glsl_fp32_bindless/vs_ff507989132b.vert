#version 450
// VS_ff507989132b  profile=vs_1_1  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[6]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 5) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 0) out vec4 _out_l0;
layout(location = 3) out vec4 _out_l3;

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
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l0 = vec4(0.0);
    _out_l3 = vec4(0.0);
    _oPos.x = dot(_in_v0.xyzw, vs_c[0].xyzw);
    _oPos.y = dot(_in_v0.xyzw, vs_c[1].xyzw);
    _oPos.z = dot(_in_v0.xyzw, vs_c[2].xyzw);
    _oPos.w = dot(_in_v0.xyzw, vs_c[3].xyzw);
    _out_l3.xy = (_in_v2.xy + vs_c[5].xy);
    r0.x = _in_v1.x;
    r0.y = vs_c[4].x;
    r0 = ps_lit(r0.xxyy);
    r0.x = r0.z;
    r1.x = _in_v1.y;
    r1.y = vs_c[4].x;
    r1 = ps_lit(r1.xxyy);
    r0.y = r1.z;
    r1.x = _in_v1.z;
    r1.y = vs_c[4].x;
    r1 = ps_lit(r1.xxyy);
    r0.z = r1.z;
    _out_l0.xyz = (r0.xyz * vs_c[4].yyy);
    _out_l0.w = _in_v1.w;
    gl_Position = _oPos;
}
