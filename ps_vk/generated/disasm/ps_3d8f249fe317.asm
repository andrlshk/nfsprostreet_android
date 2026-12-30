; PS_3d8f249fe317  sha1_dxvk=3d8f249fe317a51e9dbe250fd1fafe8ce2af4a37  bytes=984  instrs=30
; used_by: IDI_GRASSCARD_FX.grasscard.p0
; ctab_consts: 4  max_c=c5  samplers=[(1, 'DIFFUSE_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=8/30 (26.7%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c4, 1, 0, 0.1, 0.5
def c5, 0.6, 0.3, 0, 0
dcl_texcoord v0.xyz
dcl_texcoord1 v1
dcl_texcoord2 v2
dcl_texcoord3 v3
dcl_2d s0
dcl_2d s1
mov_sat r0.x, v0.z
max r1.x, c4.z, r0.x
add r0.x, -r1.x, c4.x
rcp r0.y, v3.w
mad r0.z, v3.z, r0.y, -c3.x
mad r0.x, c3.y, -r0.x, r0.z
mul r0.zw, c4.w, v3.xyxy
mad r0.yz, r0.xzw, r0.y, c4.w
add r0.w, -r0.z, c4.x
texld r1, r0.ywzw, s0
add r0.x, -r0.x, r1.x
cmp r0.x, r0.x, c4.x, c4.y
add r0.x, r0.x, v2.w
mul r0.x, r0.x, v0.z
mad r0.x, r0.x, c5.x, c5.y
mov r1.xyz, v1
mad r0.xyz, r0.x, v2, r1
mul r1.xyz, c4.xxyw, v0.xyxw
mov r1.w, c1.x
texldb r1, r1, s1
mul r0.xyz, r0, r1
mov oC0.w, r1.w
add r0.w, c4.x, -v1.w
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v1.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
