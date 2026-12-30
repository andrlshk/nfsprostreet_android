#version 450
// VS_5ca3d7c67c97  profile=vs_2_0  mode=fp32  bindless=1
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[11]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 3) in vec4 _in_v1;
layout(location = 7) in vec4 _in_v2;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;

const vec4 _def_c11 = vec4(0.0, 1.0, 0.0, 0.0);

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
    _out_l3.z = dot(_in_v1.xyzw, vs_c[8].xyzw);
    _out_l4.x = dot(_in_v0.xyzw, vs_c[4].xyzw);
    _out_l4.y = dot(_in_v0.xyzw, vs_c[5].xyzw);
    _out_l4.z = dot(_in_v0.xyzw, vs_c[6].xyzw);
    _out_l4.w = dot(_in_v0.xyzw, vs_c[7].xyzw);
    r0.x = dot(_in_v0.xyzw, vs_c[2].xyzw);
    r0.y = ((-(r0.x)) + vs_c[9].x);
    _oPos.z = r0.x;
    r0.x = (r0.y * vs_c[9].y);
    r0.x = max(r0.x, _def_c11.x);
    r0.x = min(r0.x, _def_c11.y);
    r0.x = ((-(r0.x)) + _def_c11.y);
    r1.x = ps_pow(r0.x, vs_c[9].w);
    r0.x = (r1.x * vs_c[9].z);
    r0.y = _def_c11.y;
    _out_l3.w = (r0.x * (-(vs_c[10].x)) + r0.y);
    _out_l3.xy = _in_v2.xy;
    gl_Position = _oPos;
}
