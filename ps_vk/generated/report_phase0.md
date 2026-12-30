# Phase 0 Shader & Pass Audit Report (`ps_vk`)

- **FXO effects:** `34` | **Unique VS:** `79` | **Unique PS:** `128` | **Total:** `207`
- **Profiles:** `{'ps_2_0': 70, 'ps_3_0': 58, 'vs_1_1': 13, 'vs_2_0': 40, 'vs_3_0': 26}`
- **Pass state opcodes (all 34 FX):** `[0, 3, 6, 7, 8, 9, 13, 14, 73, 99, 100, 101, 146, 147]`
- **Shared textures (`pool`):** `['HEADLIGHT_CLIP_TEXTURE', 'HEADLIGHT_TEXTURE']`
- **Unknown preshader ops:** `[]`
- **Logged hashes matched:** `52/56` (unmatched: `['FS_a2c08cbd8a96', 'FS_d366c97a84c0', 'VS_8447be58e230', 'VS_dfb48bd64aac']`)
- **PS FP16 audit tiers:** `{'fp32_only': 92, 'full_fp16_candidate': 20, 'mixed_fp16_fp32': 16}`
- **Descriptor bounds:** `max_vs_c=256`, `max_ps_c=40`, `max_vs_samp=0`, `max_ps_samp=7`

## Feature Counts Across Unique Shaders
```
ps:uses_cmp                 : 51
ps:uses_deriv               : 6
ps:uses_dp2add              : 23
ps:uses_exp                 : 4
ps:uses_log                 : 4
ps:uses_loop                : 2
ps:uses_nrm                 : 52
ps:uses_oDepth              : 5
ps:uses_pow                 : 43
ps:uses_rcp                 : 100
ps:uses_rsq                 : 40
ps:uses_texkill             : 6
ps:uses_texld_bias          : 68
vs:uses_exp                 : 24
vs:uses_lit                 : 4
vs:uses_log                 : 23
vs:uses_nrm                 : 17
vs:uses_pow                 : 27
vs:uses_rcp                 : 31
vs:uses_relative_addr       : 19
vs:uses_rsq                 : 22
vs:uses_sincos              : 3
```

## Hot Shaders Disassembly (`#08`, `#07`, `#13`, `#17`)

### Pass #08 (Main 3D, 17.57ms)
#### `PS_e6e7aff5334a` (ps_3_0, `92` ops, `3316 B`)
```asm
; PS_e6e7aff5334a  sha1_dxvk=e6e7aff5334a4af5dd7c16772a1f9b000548f954  bytes=3316  instrs=92
; used_by: IDI_WORLDNORMALMAP_FX.worldnormalmap.p0
; ctab_consts: 9  max_c=c17  samplers=[(3, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (2, 'SPECULAR_SAMPLER')]
; preshader: nin=3 nlit=0 nins=9 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul']
; fp16_audit: tier=fp32_only safe=28/92 (30.4%) pp_dst=0 reasons=['shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c13, 1, 0, -0.75, -0.5
def c14, 0.1, -1, 0, 1
def c15, 0, 1, -1, 0.5
def c16, 0.2, 10, 0.833333, 1
def c17, 0.3, 0.7, 1.5, 0
dcl_color v0.yz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord2 v3
dcl_texcoord3 v4
dcl_texcoord4 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
mul r0.xyz, c13.xxyw, v1.xyxw
mov r0.w, c6.x
texldb r1, r0, s0
texldb r0, r0, s1
mul oC0.w, r1.w, v0.y
add r0.xyz, r0, c13.w
add r0.xyz, r0, r0
nrm r2.xyz, v4
nrm r3.xyz, v2
mul r4.xyz, r2.yzxw, r3.zxyw
mad r4.xyz, r3.yzxw, r2.zxyw, -r4
mul r4.xyz, r4, v4.w
mul r4.xyz, r0.y, r4
mad r0.xyw, r0.x, r2.xyz, r4.xyz
mad r0.xyz, r0.z, r3, r0.xyw
mul r2.xyz, r0.y, c1
mad r0.xyw, c0.xyz, r0.x, r2.xyz
mad r0.xyz, c2, r0.z, r0.xyw
nrm r2.xyz, r0
dp3 r0.x, v3, v3
rsq r0.x, r0.x
mad r0.xyz, v3, r0.x, c3
nrm r3.xyz, r0
dp3_sat r0.x, r3, r2
dp3 r0.y, r2, c3
pow r1.w, r0.x, c9.x
mad r2, v1.xyx, c13.xxy, c13.yyyz
texldb r2, r2, s2
mul r0.xzw, r2.xyyz, c4.xyyz
mul r0.xzw, r1.w, r0
mov_sat r1.w, r0.y
add r0.y, r0.y, c16.x
max r2.x, c14.x, r1.w
add r1.w, -r2.x, c13.x
add r2.x, r2.x, -c14.x
rcp r2.y, v5.w
mad r2.z, v5.z, r2.y, -c12.x
mad r1.w, c12.y, -r1.w, r2.z
mov r2.w, c11.w
mad r3, r2.w, c15.xyxz, c15.wxwx
mul r4.xy, -c13.w, v5
mul r4.z, r2.y, r4.x
mad r4.w, r4.y, -r2.y, -c13.w
mad r5.xy, r4, r2.y, -c13.w
add r2.yz, r3.xxyw, r4.xzw
add r3.xy, r3.zwzw, r4.zwzw
texld r4, r2.yzzw, s4
mov r4.z, r4.x
texld r3, r3, s4
mov r4.w, r3.x
mov r5.w, -r5.y
mad r3, r2.w, c14.yzwz, c14.zwzw
add r2.yz, r5.xxw, r3.xxyw
add r3.xy, r5.xwzw, r3.zwzw
texld r6, r2.yzzw, s4
mov r4.x, r6.x
texld r3, r3, s4
mov r4.y, r3.x
add r3, -r1.w, r4
cmp r3, r3, c13.x, c13.y
dp4 r2.y, r3, r3
add r5.z, -r5.y, c13.x
texld r3, r5.xzzw, s4
add r1.w, -r1.w, r3.x
cmp r1.w, r1.w, c13.x, c13.y
add r1.w, r2.y, r1.w
mad r1.w, r1.w, c16.x, v3.w
mul_sat r2.x, r2.x, c16.y
mul_sat r1.w, r1.w, r2.x
mul r2.x, r0.y, c16.z
mad_sat r0.y, r0.y, c16.z, c16.w
max r3.x, r2.x, c13.y
mul r2.x, r1.w, r3.x
mad r0.y, r0.y, c17.x, c17.y
mul r2.yzw, r0.y, c8.xxyz
mad r3.xyz, c7, r2.x, r2.yzw
mad r2.xyz, r2.yzw, c17.z, r3
texld r3, v1.zwzw, s3
mul r1.xyz, r1, r3.x
mad r3.yzw, r1.xxyz, -r2.xxyz, c13.x
mul r1.xyz, r2, r1
mul r0.xyz, r0.xzw, r3.yzw
mul r0.xyz, r1.w, r0
mad r0.xyz, r0, r3.x, r1
add r0.w, c13.x, -v0.z
mul r1.xyz, r0.w, c10
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
```
#### `PS_9b4083cc5bf6` (ps_3_0, `103` ops, `3140 B`)
```asm
; PS_9b4083cc5bf6  sha1_dxvk=9b4083cc5bf6132857c27eb95f11c90d90e3944f  bytes=3140  instrs=103
; used_by: IDI_CAR_FX.MatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c17  samplers=[(0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER'), (3, 'SHADOWMAP_SAMPLER'), (1, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'cmp']
; fp16_audit: tier=fp32_only safe=13/103 (12.6%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c14, -0.001, 0, 1, 3.1
def c15, 0.333, 0.01, 0.1, 0.5
def c16, 0.2, 10, 0, 0
def c17, 0, 0.5, -1, 1
dcl_color v0.xyz
dcl_color1 v1.xyz
dcl_texcoord v2
dcl_texcoord1 v3.xyz
dcl_texcoord2 v4
dcl_texcoord4 v5
dcl_texcoord5 v6
dcl_2d s0
dcl_3d s1
dcl_cube s2
dcl_2d s3
mov r0, c17
mad r1, c9.w, r0.zxwx, r0.xwxw
mul r2.xy, c15.w, v4
rcp r2.z, v4.w
mad r3.w, r2.x, r2.z, c15.w
mad r3.z, r2.y, -r2.z, -c15.w
add r1.xy, r1, r3.wzzw
texld r4, r1, s3
mul r3.xy, r2, r2.z
mad r2.xy, r2, r2.z, c15.w
mad r1.x, v4.z, r2.z, -c10.x
add r5, r3.xzxz, c17.xyyx
mad r3.xy, r3, c17.wzzw, c17
add r1.yz, r1.xzw, r5.xzw
add r3.zw, r5.xyxy, r5.xyxy
texld r5, r1.yzzw, s3
mov r4.y, r5.x
mad r0, c9.w, r0.xwxz, r0.yxyx
add r0, r3.xyxy, r0
texld r5, r0, s3
mov r4.z, r5.x
texld r0, r0.zwzw, s3
mov r4.w, r0.x
nrm r0.xyz, v6
dp3_sat r0.w, c4, r0
max r1.y, c15.z, r0.w
add r0.w, -r1.y, c14.z
add r1.y, r1.y, -c15.z
mad r0.w, c10.y, -r0.w, r1.x
add r4, r4, -r0.w
cmp r4, r4, c14.z, c14.y
dp4 r1.x, r4, r4
add r2.w, -r2.y, c14.z
texld r2, r2.xwzw, s3
add r0.w, -r0.w, r2.x
cmp r0.w, r0.w, c14.z, c14.y
add r0.w, r1.x, r0.w
mul r0.w, r0.w, c16.x
mul r1.xz, r3.zyw, r3.zyw
mad_sat r1.xz, r1, -r1, c14.z
mad r0.w, r1.x, r1.z, -r0.w
add r0.w, -r0.w, c14.z
mul_sat r1.x, r1.y, c16.y
mad r0.w, r1.x, r0.w, -c11.x
add_sat r0.w, r0.w, c14.z
add_sat r1.x, r0.w, c15.w
dp3 r1.y, v0, c15.x
texldb r2, v2, s0
add r1.z, -r2.w, c14.z
mul r1.z, r1.z, c8.x
lrp r3.xyz, r1.z, v0, r1.y
mul r1.yzw, r2.xxyz, r3.xxyz
mul r1.xyz, r1.x, r1.yzw
mul r1.xyz, r1, v2.z
add r1.w, c14.x, v5.w
cmp r1.w, r1.w, c14.y, c14.z
add r1.w, r1.w, c13.x
mul r2.xyz, c14.w, v3
texld r3, r2, s1
texld r4, v3, s1
add r2.xyz, r3, r4
add r2.xyz, r2, -c14.z
mad r2.xyz, r2, v5.w, r0
nrm r3.xyz, r2
cmp r2.xyz, -r1.w, r3, r0
nrm r3.xyz, v5
dp3 r1.w, -r3, r2
add r1.w, r1.w, r1.w
mad r2.xyz, r2, -r1.w, -r3
dp3_sat r1.w, r2, c4
pow r2.x, r1.w, c12.y
mov r4.xyz, c7
mad r4.xyz, r4, r2.x, c6
mul r4.xyz, r4, c5
min r5.xy, c8.yzzw, r2.w
mov oC0.w, r2.w
add r2.yz, -r5.xxyw, c14.z
mul r1.w, r2.x, r2.y
mul r2.xyw, r4.xyz, r1.w
mul r2.xyw, r2, v2.z
mad r1.xyz, r2.xyw, r0.w, r1
dp3 r0.w, -r3, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r3
dp3 r2.x, r0, c0
dp3 r2.y, r0, c1
dp3 r2.w, r0, c2
texld r0, r2.xyw, s2
add r2.xyw, -r0.xyz, c3.x
max r3.xyz, c15.y, r2.xyw
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.w, r3.z
mul r0.xyz, r0, r2.xyw
mul r0.xyz, r0, v1
mul r0.xyz, r2.z, r0
mul r0.xyz, r0, v6.w
mad r0.xyz, r0, v2.z, r1
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
```
#### `PS_744b977e25c3` (ps_3_0, `60` ops, `1704 B`)
```asm
; PS_744b977e25c3  sha1_dxvk=744b977e25c31412bfa599299a8700cdd872e6e0  bytes=1704  instrs=60
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0
; ctab_consts: 7  max_c=c10  samplers=[(2, 'AMBIENT_SAMPLER'), (1, 'DIFFUSE_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=13/60 (21.7%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c7, 1, 0, 0.1, 0.5
def c8, -1, 0, 1, 0.5
def c9, 0.2, 10, 0.833333, 1
def c10, 0.3, 0.7, 1.5, 0
dcl_color v0.yzw
dcl_texcoord v1
dcl_texcoord1 v2
dcl_texcoord2 v3.x
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c7.xxyw, v1.xyxw
mov r0.w, c3.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
texld r1, v1.zwzw, s2
mul r0.xyz, r0, r1.x
mov r1, c8
mad r2, c5.w, r1.yzyx, r1.wywy
mul r3.xy, c7.w, v2
rcp r0.w, v2.w
mul r3.z, r3.x, r0.w
mad r3.w, r3.y, -r0.w, c7.w
mad r4.xy, r3, r0.w, c7.w
mad r0.w, v2.z, r0.w, -c6.x
add r2, r2, r3.zwzw
texld r3, r2, s0
mov r3.z, r3.x
texld r2, r2.zwzw, s0
mov r3.w, r2.x
mov_sat r1.w, v0.w
max r2.x, c7.z, r1.w
add r1.w, -r2.x, c7.x
add r2.x, r2.x, -c7.z
mad r0.w, c6.y, -r1.w, r0.w
mov r4.w, -r4.y
mad r1, c5.w, r1.xyzy, r1.yzyz
add r1, r4.xwxw, r1
texld r5, r1, s0
mov r3.x, r5.x
texld r1, r1.zwzw, s0
mov r3.y, r1.x
add r1, r3, -r0.w
cmp r1, r1, c7.x, c7.y
dp4 r1.x, r1, r1
add r4.z, -r4.y, c7.x
texld r3, r4.xzzw, s0
add r0.w, -r0.w, r3.x
cmp r0.w, r0.w, c7.x, c7.y
add r0.w, r1.x, r0.w
mad r0.w, r0.w, c9.x, v3.x
mul_sat r1.x, r2.x, c9.y
mul_sat r0.w, r0.w, r1.x
add r1.x, c9.x, v0.w
mul r1.y, r1.x, c9.z
mad_sat r1.x, r1.x, c9.z, c9.w
max r2.x, r1.y, c7.y
mul r0.w, r0.w, r2.x
mad r1.x, r1.x, c10.x, c10.y
mul r1.xyz, r1.x, c2
mad r2.xyz, c1, r0.w, r1
mad r1.xyz, r1, c10.z, r2
mul r0.xyz, r0, r1
add r0.w, c7.x, -v0.z
mul r1.xyz, r0.w, c4
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
```
#### `PS_ffa1e1230b8d` (ps_3_0, `58` ops, `1608 B`)
```asm
; PS_ffa1e1230b8d  sha1_dxvk=ffa1e1230b8dbff3093d23da4e22023e1e45bebb  bytes=1608  instrs=58
; used_by: IDI_WORLD_FX.world.p0
; ctab_consts: 7  max_c=c10  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=11/58 (19.0%) pp_dst=0 reasons=['shadow_R32F_samplers:[1]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c7, 1, 0, 0.1, 0.5
def c8, -1, 0, 1, 0.5
def c9, 0.2, 10, 0.833333, 1
def c10, 0.3, 0.7, 2.5, 0
dcl_color v0.xy
dcl_texcoord v1
dcl_texcoord1 v2
dcl_2d s0
dcl_2d s1
mul r0.xyz, c7.xxyw, v1.xyxw
mov r0.w, c4.x
texldb r0, r0, s0
mul oC0.w, r0.w, v0.x
mov r1, c8
mad r2, c5.w, r1.yzyx, r1.wywy
mul r3.xy, c7.w, v2
rcp r0.w, v2.w
mul r3.z, r3.x, r0.w
mad r3.w, r3.y, -r0.w, c7.w
mad r4.xy, r3, r0.w, c7.w
mad r0.w, v2.z, r0.w, -c6.x
add r2, r2, r3.zwzw
texld r3, r2, s1
mov r3.z, r3.x
texld r2, r2.zwzw, s1
mov r3.w, r2.x
mov_sat r1.w, v1.z
max r2.x, c7.z, r1.w
add r1.w, -r2.x, c7.x
add r2.x, r2.x, -c7.z
mad r0.w, c6.y, -r1.w, r0.w
mov r4.w, -r4.y
mad r1, c5.w, r1.xyzy, r1.yzyz
add r1, r4.xwxw, r1
texld r5, r1, s1
mov r3.x, r5.x
texld r1, r1.zwzw, s1
mov r3.y, r1.x
add r1, r3, -r0.w
cmp r1, r1, c7.x, c7.y
dp4 r1.x, r1, r1
add r4.z, -r4.y, c7.x
texld r3, r4.xzzw, s1
add r0.w, -r0.w, r3.x
cmp r0.w, r0.w, c7.x, c7.y
add r0.w, r1.x, r0.w
mad r0.w, r0.w, c9.x, v1.w
mul_sat r1.x, r2.x, c9.y
mul_sat r0.w, r0.w, r1.x
add r1.x, c9.x, v1.z
mul r1.y, r1.x, c9.z
mad_sat r1.x, r1.x, c9.z, c9.w
max r2.x, r1.y, c7.y
mul r0.w, r0.w, r2.x
mad r1.x, r1.x, c10.x, c10.y
mul r1.xyz, r1.x, c3
mul r1.xyz, r1, c10.z
mad r1.xyz, c2, r0.w, r1
mul r0.xyz, r0, r1
add r0.w, c7.x, -v0.y
mul r1.xyz, r0.w, c1
mad r0.xyz, r0, v0.y, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
```

### Pass #07 / #00 (R32F Depth / LiSPSM Shadow)
#### `PS_38790c3921ea` (ps_2_0, `3` ops, `148 B`)
```asm
; PS_38790c3921ea  sha1_dxvk=38790c3921eafdc6e351e35308208ce8749fd997  bytes=148  instrs=3
; used_by: IDI_ALWAYSFACING_FX.depth.p0, IDI_ALWAYSFACING_FX.RenderLiSPSMMatrixPalette.p0, IDI_ALWAYSFACING_FX.RenderLiSPSM.p0, IDI_CARNORMALMAP_FX.DepthMatrixPalette.p0, IDI_CARNORMALMAP_FX.depth.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMMatrixPalette.p0, IDI_CARNORMALMAP_FX.RenderLiSPSM.p0, IDI_CARVINYL_FX.DepthMatrixPalette.p0 ...
; ctab_consts: 0  max_c=c-1  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/3 (0.0%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
dcl t0.xy
rcp r0.w, t0.y
mul r0, r0.w, t0.x
mov oC0, r0
```
#### `PS_77fb55ba978a` (ps_2_0, `7` ops, `356 B`)
```asm
; PS_77fb55ba978a  sha1_dxvk=77fb55ba978a5d7ab69784b7fd933dc563db0f25  bytes=356  instrs=7
; used_by: IDI_ALWAYSFACING_FX.RenderLiSPSMAlphaTex.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMAlphaTex.p0, IDI_CARVINYL_FX.RenderLiSPSMAlphaTex.p0, IDI_CAR_FX.RenderLiSPSMAlphaTex.p0, IDI_FLAG_FX.RenderLiSPSMAlphaTex.p0, IDI_GHOSTCAR_FX.RenderLiSPSMAlphaTex.p0, IDI_GRASSCARD_FX.RenderLiSPSMAlphaTex.p0, IDI_TREELEAVES_FX.RenderLiSPSMAlphaTex.p0 ...
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=3/7 (42.9%) pp_dst=0 reasons=['texkill_compare', 'transcendental_or_rcp:rcp']

ps_2_0
def c1, 1, 0, 0, 0
dcl t0
dcl_2d s0
texld r0, t0, s0
add r0, r0.w, -c0.x
texkill r0
rcp r0.x, t0.w
mul r0.xyz, r0.x, t0.z
mov r0.w, c1.x
mov oC0, r0
```
#### `VS_75f9118eb531` (vs_2_0, `22` ops, `1728 B`)
```asm
; VS_75f9118eb531  sha1_dxvk=75f9118eb531ea8ed68574baa8fea01bff29b428  bytes=1728  instrs=22
; used_by: IDI_CARNORMALMAP_FX.DepthMatrixPalette.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMMatrixPalette.p0, IDI_CARVINYL_FX.DepthMatrixPalette.p0, IDI_CARVINYL_FX.RenderLiSPSMMatrixPalette.p0, IDI_CAR_FX.DepthMatrixPalette.p0, IDI_CAR_FX.RenderLiSPSMMatrixPalette.p0, IDI_GHOSTCAR_FX.DepthMatrixPalette.p0, IDI_GHOSTCAR_FX.RenderLiSPSMMatrixPalette.p0
; ctab_consts: 2  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c68, 15.1, 4, 1, 0
def c69, 10, 0, 1, 0
dcl_position v0
dcl_color v1
mul r0.x, v1.z, c68.x
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c68.y
mova a0.x, r0.x
mov r0.zw, c68
mad r0.xyz, c3[a0.x].xyxw, r0.zzw, r0.wwzw
mad r1.xyz, v0.xyxw, c69.xxyw, c69.yyzw
dp3 r0.w, r1, r0
mad r1, v0.xyzx, c69.xxxy, c69.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 r1.x, r0, c66
dp4 r1.y, r0, c67
mov oPos.zw, r1.xyxy
mov oT0.xy, r1
```

### Pass #13 (Half-res 1200x540, 1.75ms / 1 draw!)
#### `PS_5923652b3203` (ps_2_0, `57` ops, `1544 B`)
```asm
; PS_5923652b3203  sha1_dxvk=5923652b32034ab31511c32f280ba3a4528db56a  bytes=1544  instrs=57
; used_by: IDI_SCREENEFFECT_FX.DownScaleForBloom.p0
; ctab_consts: 2  max_c=c15  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/57 (1.8%) pp_dst=14 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c14, 0.01, -1, 0, 1
def c15, 0.5, 0, 0, 0
dcl t0.xy
dcl_2d s0
add r0.xy, t0, c1
add r1.xy, t0, c0
add r2.xy, t0, c2
add r3.xy, t0, c3
add r4.xy, t0, c4
add r5.xy, t0, c5
add r6.xy, t0, c6
add r7.xy, t0, c7
add r8.xy, t0, c8
texld_pp r0, r0, s0
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
texld_pp r7, r7, s0
texld_pp r8, r8, s0
mul_pp r0.xyz, r0, c1.w
mad r0.xyz, c0.w, r1, r0
mad r0.xyz, c2.w, r2, r0
mad r0.xyz, c3.w, r3, r0
mad r0.xyz, c4.w, r4, r0
mad r0.xyz, c5.w, r5, r0
mad r0.xyz, c6.w, r6, r0
mad r0.xyz, c7.w, r7, r0
mad r0.xyz, c8.w, r8, r0
add r1.xy, t0, c9
add r2.xy, t0, c10
add r3.xy, t0, c11
add r4.xy, t0, c12
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
mad r0.xyz, c9.w, r1, r0
mad r0.xyz, c10.w, r2, r0
mad r0.xyz, c11.w, r3, r0
mad r0.xyz, c12.w, r4, r0
add r1.xyz, -r0, c13.x
max r2.xyz, c14.x, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul r0.xyz, r0, r1
max r1.x, r0.x, r0.y
max r2.x, r1.x, r0.z
add r0.w, r2.x, c14.y
max r1.x, r0.w, c14.z
add r0.w, r1.x, c14.w
add r1.x, r1.x, r1.x
rcp r0.w, r0.w
mul r0.w, r1.x, r0.w
mul r1.xyz, r0, r0.w
mad r0.xyz, r0, c15.x, r1
mov r0.w, c14.z
mov oC0, r0
```
#### `VS_45aee0ae97e9` (vs_1_1, `2` ops, `144 B`)
```asm
; VS_45aee0ae97e9  sha1_dxvk=45aee0ae97e9e3796d4afcfd1612a02890cd89b8  bytes=144  instrs=2
; used_by: IDI_SCREENEFFECT_FX.ConvertYUVToRGB.p0, IDI_SCREENEFFECT_FX.CombineReflectionColourAndHeadlightAlpha.p0, IDI_SCREENEFFECT_FX.BlendTextures.p0, IDI_SCREENEFFECT_FX.DownScaleForBloom.p0, IDI_SCREENEFFECT_FX.DownScale2x2ForMotionBlur.p0, IDI_SCREENEFFECT_FX.DownScale2x2.p0, IDI_SCREENEFFECT_FX.DownScale4x4.p0, IDI_SCREENEFFECT_FX.GaussBlur5x5.p0 ...
; ctab_consts: 0  max_c=c-1  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
dcl_position v0
dcl_texcoord v1
mov oPos, v0
mov oT0, v1
```

### Pass #17 (Post FX + UI, 3.02ms)
#### `PS_f5f2e95b5f3a` (ps_2_0, `5` ops, `320 B`)
```asm
; PS_f5f2e95b5f3a  sha1_dxvk=f5f2e95b5f3a27d27be1f457c1beeee413929cd3  bytes=320  instrs=5
; used_by: IDI_STANDARD_FX.standard.p0, IDI_WORLDDECAL_FX.Skid.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'OPACITY_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=5/5 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl v0
dcl t0.xy
dcl t1.xy
dcl_2d s0
dcl_2d s1
texld r0, t1, s1
texld r1, t0, s0
mul r1.w, r0.w, r1.w
mul r0, r1, v0
mov oC0, r0
```
#### `PS_b54bef3c69c5` (ps_2_0, `40` ops, `1660 B`)
```asm
; PS_b54bef3c69c5  sha1_dxvk=b54bef3c69c5fd5f50c611780e145db3b7922325  bytes=1660  instrs=40
; used_by: IDI_VISUALTREATMENT_FX.visualtreatment.p0
; ctab_consts: 4  max_c=c8  samplers=[(1, 'BLOOM_SAMPLER'), (0, 'DIFFUSE_SAMPLER')]
; preshader: nin=4 nlit=0 nins=5 ops=['rcp', 'mul', 'rcp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=8/40 (20.0%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:exp', 'transcendental_or_rcp:log', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c7, 0.01, 1.8, 1, 0.4
def c8, 0, 0, 0, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s1
texld r1, t0, s0
add r0.w, t0.y, -c4.y
mov r2.w, c4.y
mad r2.y, r0.w, -c0.x, r2.w
mov r2.x, t0.x
add r2.xy, -r2, c4
dp2add r0.w, r2, r2, c8.x
rsq r0.w, r0.w
rcp r0.w, r0.w
min r2.x, c4.z, r0.w
add r0.w, -r2.x, c4.z
mov r2.z, c7.z
mad r2.x, r0.w, -c1.x, r2.z
mul r0.w, r0.w, c1.x
mov r3.xyz, c2
mad r2.xyz, r2.x, r3, c5
log r3.x, r0.x
log r3.y, r0.y
log r3.z, r0.z
mul r0.xyz, r3, c7.y
exp r3.x, r0.x
exp r3.y, r0.y
exp r3.z, r0.z
mul r0.xyz, r3, c6.x
add_sat r3.xyz, r0, r0
add r3.xyz, -r3, c7.z
add r4.xyz, -r1, c3.x
max r5.xyz, c7.x, r4
rcp r4.x, r5.x
rcp r4.y, r5.y
rcp r4.z, r5.z
mul_sat r4.xyz, r1, r4
add r4.xyz, -r4, c7.z
mad r3.xyz, r3, -r4, c7.z
mad r0.xyz, r0, c7.w, r3
mad r2.xyz, r2, c4.w, -r0
mad r2.xyz, r0.w, r2, r0
mad r1.xyz, r0.w, r0, r2
mov oC0, r1
```
#### `PS_2fb9ed824941` (ps_2_0, `41` ops, `1724 B`)
```asm
; PS_2fb9ed824941  sha1_dxvk=2fb9ed8249410ce2240d3d58014f735e3843f82a  bytes=1724  instrs=41
; used_by: IDI_VISUALTREATMENT_FX.visualtreatment_enchanced.p0
; ctab_consts: 5  max_c=c9  samplers=[(1, 'BLOOM_SAMPLER'), (0, 'DIFFUSE_SAMPLER')]
; preshader: nin=4 nlit=0 nins=5 ops=['rcp', 'mul', 'rcp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=9/41 (22.0%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:exp', 'transcendental_or_rcp:log', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c8, 0.01, 1.8, 1, 0.4
def c9, 0, 0, 0, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s1
texld r1, t0, s0
add r0.w, t0.y, -c4.y
mov r2.w, c4.y
mad r2.y, r0.w, -c0.x, r2.w
mov r2.x, t0.x
add r2.xy, -r2, c4
dp2add r0.w, r2, r2, c9.x
rsq r0.w, r0.w
rcp r0.w, r0.w
min r2.x, c4.z, r0.w
add r0.w, -r2.x, c4.z
mov r2.z, c8.z
mad r2.x, r0.w, -c1.x, r2.z
mul r0.w, r0.w, c1.x
mov r3.xyz, c2
mad r2.xyz, r2.x, r3, c5
log r3.x, r0.x
log r3.y, r0.y
log r3.z, r0.z
mul r0.xyz, r3, c8.y
exp r3.x, r0.x
exp r3.y, r0.y
exp r3.z, r0.z
mul r0.xyz, r3, c7.x
add_sat r3.xyz, r0, r0
add r3.xyz, -r3, c8.z
add r4.xyz, -r1, c3.x
max r5.xyz, c8.x, r4
rcp r4.x, r5.x
rcp r4.y, r5.y
rcp r4.z, r5.z
mul_sat r4.xyz, r1, r4
add r4.xyz, -r4, c8.z
mad r3.xyz, r3, -r4, c8.z
mad r0.xyz, r0, c8.w, r3
lrp r3.xyz, c6.w, c6, r0
mad r0.xyz, r2, c4.w, -r3
mad r0.xyz, r0.w, r0, r3
mad r1.xyz, r0.w, r3, r0
mov oC0, r1
```
#### `VS_4de1f587127a` (vs_1_1, `7` ops, `460 B`)
```asm
; VS_4de1f587127a  sha1_dxvk=4de1f587127ae41deee6aff114ecc60544369c3e  bytes=460  instrs=7
; used_by: IDI_STANDARD_FX.standard.p0, IDI_WORLDDECAL_FX.Scrape.p0, IDI_WORLDDECAL_FX.Skid.p0
; ctab_consts: 2  max_c=c5  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
def c5, 2, 1, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
add oT0, v2, c4
mul oD0, v1, c5.xxxy
mov oT1, v3
```
#### `VS_a423b1257461` (vs_2_0, `2` ops, `144 B`)
```asm
; VS_a423b1257461  sha1_dxvk=a423b125746130a9d639eb7aaee3180738b4aa75  bytes=144  instrs=2
; used_by: IDI_VISUALTREATMENT_FX.composite_blur.p0, IDI_VISUALTREATMENT_FX.visualtreatment_simple_enhanced.p0, IDI_VISUALTREATMENT_FX.visualtreatment_simple.p0, IDI_VISUALTREATMENT_FX.visualtreatment_enchanced.p0, IDI_VISUALTREATMENT_FX.visualtreatment.p0
; ctab_consts: 0  max_c=c-1  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
dcl_position v0
dcl_texcoord v1
mov oPos, v0
mov oT0, v1
```
