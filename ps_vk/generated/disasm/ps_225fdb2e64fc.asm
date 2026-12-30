; PS_225fdb2e64fc  sha1_dxvk=225fdb2e64fc4b51efbf6f5277cc8b6868c9dd58  bytes=1276  instrs=46
; used_by: IDI_SCREENEFFECT_FX.TwoPassBlur.p0
; ctab_consts: 1  max_c=c14  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/46 (0.0%) pp_dst=31 reasons=['texcoord_math']

ps_2_0
dcl t0.xy
dcl_2d s0
add_pp r0.xy, t0, c1
add_pp r1.xy, t0, c0
add_pp r2.xy, t0, c2
add_pp r3.xy, t0, c3
add_pp r4.xy, t0, c4
add_pp r5.xy, t0, c5
add_pp r6.xy, t0, c6
add_pp r7.xy, t0, c7
add_pp r8.xy, t0, c8
texld_pp r0, r0, s0
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
texld_pp r7, r7, s0
texld_pp r8, r8, s0
mul_pp r0, r0, c1.w
mad r0, c0.w, r1, r0
mad r0, c2.w, r2, r0
mad r0, c3.w, r3, r0
mad r0, c4.w, r4, r0
mad r0, c5.w, r5, r0
mad r0, c6.w, r6, r0
mad r0, c7.w, r7, r0
mad r0, c8.w, r8, r0
add_pp r1.xy, t0, c9
add_pp r2.xy, t0, c10
add_pp r3.xy, t0, c11
add_pp r4.xy, t0, c12
add_pp r5.xy, t0, c13
add_pp r6.xy, t0, c14
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
mad r0, c9.w, r1, r0
mad r0, c10.w, r2, r0
mad r0, c11.w, r3, r0
mad r0, c12.w, r4, r0
mad r0, c13.w, r5, r0
mad r0, c14.w, r6, r0
mov oC0, r0
