; PS_d4770860afa8  sha1_dxvk=d4770860afa843ad13ceabe433b0c36b5256de41  bytes=284  instrs=4
; used_by: IDI_DEBUGPOLY_FX.screen_poly_multiply_textures_alpha.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MISCMAP1_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=4/4 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s0
texld r1, t0, s1
mul r1.xyz, r0, r1.w
mov oC0, r1
