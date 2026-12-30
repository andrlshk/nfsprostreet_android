; PS_f6f828c2deb4  sha1_dxvk=f6f828c2deb456268436408d05b2438fcdf5d8bb  bytes=248  instrs=4
; used_by: IDI_DEBUGPOLY_FX.screen_poly_alpha_texture.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=4/4 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, 1, 0, 0, 0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mov r0.xyz, r0.w
mov r0.w, c0.x
mov oC0, r0
