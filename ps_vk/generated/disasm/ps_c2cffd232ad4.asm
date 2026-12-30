; PS_c2cffd232ad4  sha1_dxvk=c2cffd232ad4a4321468c9db356fe85fe1fcd5a4  bytes=1292  instrs=49
; used_by: IDI_SCREENEFFECT_FX.DownScale4x4.p0
; ctab_consts: 1  max_c=c16  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/49 (0.0%) pp_dst=32 reasons=['texcoord_math']

ps_2_0
def c16, 0.0625, 0, 0, 0
dcl t0.xy
dcl_2d s0
add_pp r0.xy, t0, c0
add_pp r1.xy, t0, c1
add_pp r2.xy, t0, c2
add_pp r3.xy, t0, c3
add_pp r4.xy, t0, c4
add_pp r5.xy, t0, c5
add_pp r6.xy, t0, c6
add_pp r7.xy, t0, c7
add_pp r8.xy, t0, c8
add_pp r9.xy, t0, c9
texld_pp r0, r0, s0
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
texld_pp r7, r7, s0
texld_pp r8, r8, s0
texld_pp r9, r9, s0
add r0, r0, r1
add r0, r2, r0
add r0, r3, r0
add r0, r4, r0
add r0, r5, r0
add r0, r6, r0
add r0, r7, r0
add r0, r8, r0
add r0, r9, r0
add_pp r1.xy, t0, c10
add_pp r2.xy, t0, c11
add_pp r3.xy, t0, c12
add_pp r4.xy, t0, c13
add_pp r5.xy, t0, c14
add_pp r6.xy, t0, c15
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
add r0, r0, r1
add r0, r2, r0
add r0, r3, r0
add r0, r4, r0
add r0, r5, r0
add r0, r6, r0
mul r0, r0, c16.x
mov oC0, r0
