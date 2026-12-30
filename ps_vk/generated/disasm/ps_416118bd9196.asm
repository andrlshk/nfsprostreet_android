; PS_416118bd9196  sha1_dxvk=416118bd919685605ccdccc42f2b56d2888d40a7  bytes=852  instrs=23
; used_by: IDI_WORLD_FX.world.p0
; ctab_consts: 5  max_c=c6  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=4/23 (17.4%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c5, 0, 0.2, 0.833333, 1
def c6, 0.3, 0.7, 2.5, 0
dcl v0.xy
dcl t0.xyz
dcl_2d s0
add r0.w, t0.z, c5.y
mad_sat r0.x, r0.w, c5.z, c5.w
mul r0.y, r0.w, c5.z
mad r0.x, r0.x, c6.x, c6.y
mul r1.xyz, r0.x, c3
mul r1.xyz, r1, c6.z
max r1.w, r0.y, c5.x
mad r0.xyz, c2, r1.w, r1
mov r1.xy, t0
mov r1.z, c5.x
mov r1.w, c4.x
texldb r1, r1, s0
mul r0.xyz, r0, r1
mul r1.w, r1.w, v0.x
add r0.w, -v0.y, c5.w
mul r2.xyz, r0.w, c1
mad r0.xyz, r0, v0.y, r2
add r2.xyz, r0, c0.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r1.xyz, r0, r3
mov oC0, r1
