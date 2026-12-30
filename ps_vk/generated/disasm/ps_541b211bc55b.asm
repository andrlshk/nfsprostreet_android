; PS_541b211bc55b  sha1_dxvk=541b211bc55b336e6d69f6025c72d4778730c5de  bytes=344  instrs=6
; used_by: IDI_SCREENEFFECT_FX.CompositeSmoke.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MISCMAP1_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=6/6 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, 1, 0.5, 0, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s0
texld r1, t0, s1
add r0.w, -r1.w, c0.x
mad r0.xyz, r0, r0.w, r1
mul r0.w, r1.w, c0.y
mov oC0, r0
