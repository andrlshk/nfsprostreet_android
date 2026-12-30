; PS_d26a5406eb67  sha1_dxvk=d26a5406eb67156d12844869d3c47defba6dca0c  bytes=488  instrs=10
; used_by: IDI_VISUALTREATMENT_FX.visualtreatment_simple_enhanced.p0
; ctab_consts: 2  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=5/10 (50.0%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c2, 0.01, 1, 0, 0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
add r1.xyz, -r0, c0.x
max r2.xyz, c2.x, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul_sat r0.xyz, r0, r1
lrp r1.xyz, c1.w, c1, r0
mov r1.w, c2.y
mov oC0, r1
