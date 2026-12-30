; PS_64059eb8d967  sha1_dxvk=64059eb8d9677ec7612b87452529f7f9b25b912d  bytes=460  instrs=11
; used_by: IDI_FLAG_FX.flag.p0
; ctab_consts: 2  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=6/11 (54.5%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c2, 0, 1, 0, 0
dcl t0.xy
dcl_2d s0
mov r0.xy, t0
mov r0.z, c2.x
mov r0.w, c1.x
texldb r0, r0, s0
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r0.xyz, r0, r2
mov r0.w, c2.y
mov oC0, r0
