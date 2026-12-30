; PS_bc1771fcd554  sha1_dxvk=bc1771fcd554f1222886c116d734b1ba0d6847b9  bytes=916  instrs=23
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0
; ctab_consts: 5  max_c=c6  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=19/23 (82.6%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_3_0
def c5, 1, 0, 0.2, 0.833333
def c6, 0.3, 0.7, 1.5, 0
dcl_color v0.yzw
dcl_texcoord v1
dcl_2d s0
dcl_2d s1
mul r0.xyz, c5.xxyw, v1.xyxw
mov r0.w, c3.x
texldb r0, r0, s0
mul oC0.w, r0.w, v0.y
texld r1, v1.zwzw, s1
mul r0.xyz, r0, r1.x
add r0.w, c5.z, v0.w
mul r1.x, r0.w, c5.w
mad_sat r0.w, r0.w, c5.w, c5.x
max r2.x, r1.x, c5.y
mad r0.w, r0.w, c6.x, c6.y
mul r1.xyz, r0.w, c2
mad r2.xyz, c1, r2.x, r1
mad r1.xyz, r1, c6.z, r2
mul r0.xyz, r0, r1
add r0.w, c5.x, -v0.z
mul r1.xyz, r0.w, c4
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
