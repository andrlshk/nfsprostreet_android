; PS_a1fc21af5f67  sha1_dxvk=a1fc21af5f673b10b14dabd9b2e74a08fa767b01  bytes=436  instrs=11
; used_by: IDI_GHOSTCAR_FX.NoMatrixPalette.p0, IDI_GHOSTCAR_FX.MatrixPalette.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'ENVIROMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=2/11 (18.2%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'transcendental_or_rcp:rcp']

ps_2_0
def c1, 0.75, 1, 0, 0
dcl v0.xyz
dcl t0.xyz
dcl_cube s0
texld r0, t0, s0
mul r0.xyz, r0, v0
mul r1.xyz, r0, c1.x
mov r0.w, c1.x
mad r0.xyz, r0, r0.w, c0.x
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul r0.xyz, r1, r2
mov r0.w, c1.y
mov oC0, r0
