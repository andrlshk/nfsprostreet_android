#version 450
// VS_9397fb3368dd  profile=vs_2_0  mode=fp32  bindless=0
#ifndef PS_VK_SAFE_MATH
#define PS_VK_SAFE_MATH 1
#endif

layout(set = 0, binding = 0, std140) uniform VsConsts { vec4 vs_c[1]; };

layout(location = 0) in vec4 _in_v0;
layout(location = 7) in vec4 _in_v1;
layout(location = 8) in vec4 _in_v2;
layout(location = 9) in vec4 _in_v3;
layout(location = 10) in vec4 _in_v4;
layout(location = 11) in vec4 _in_v5;
layout(location = 12) in vec4 _in_v6;
layout(location = 13) in vec4 _in_v7;
layout(location = 14) in vec4 _in_v8;
layout(location = 3) out vec4 _out_l3;
layout(location = 4) out vec4 _out_l4;
layout(location = 5) out vec4 _out_l5;
layout(location = 6) out vec4 _out_l6;
layout(location = 7) out vec4 _out_l7;
layout(location = 8) out vec4 _out_l8;
layout(location = 9) out vec4 _out_l9;
layout(location = 10) out vec4 _out_l10;


void main() {
    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);
    _out_l3 = vec4(0.0);
    _out_l4 = vec4(0.0);
    _out_l5 = vec4(0.0);
    _out_l6 = vec4(0.0);
    _out_l7 = vec4(0.0);
    _out_l8 = vec4(0.0);
    _out_l9 = vec4(0.0);
    _out_l10 = vec4(0.0);
    _oPos = _in_v0.xyzw;
    _out_l3.xy = _in_v1.xy;
    _out_l4.xy = _in_v2.xy;
    _out_l5.xy = _in_v3.xy;
    _out_l6.xy = _in_v4.xy;
    _out_l7.xy = _in_v5.xy;
    _out_l8.xy = _in_v6.xy;
    _out_l9.xy = _in_v7.xy;
    _out_l10.xy = _in_v8.xy;
    gl_Position = _oPos;
}
