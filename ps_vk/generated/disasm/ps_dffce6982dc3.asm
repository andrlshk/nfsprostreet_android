; PS_dffce6982dc3  sha1_dxvk=dffce6982dc3fb0112629020adf28373c7706c0d  bytes=616  instrs=5
; used_by: IDI_SCREENEFFECT_FX.BlendTextures.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MISCMAP1_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=5/5 (100.0%) pp_dst=3 reasons=[]

ps_2_0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld_pp r0, t0, s1
texld_pp r1, t0, s0
mul_pp r0, r0, c1.w
mad r0, r1, c0.w, r0
mov oC0, r0
