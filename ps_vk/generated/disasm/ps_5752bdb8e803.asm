; PS_5752bdb8e803  sha1_dxvk=5752bdb8e803c580355542b45baa5c31133c5124  bytes=1720  instrs=62
; used_by: IDI_WATER_FX.water.p0
; ctab_consts: 4  max_c=c12  samplers=[(2, 'MISCMAP1_SAMPLER'), (0, 'PCA_COMPONENTS0_SAMPLER'), (1, 'PCA_COMPONENTS1_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=24/62 (38.7%) pp_dst=0 reasons=['shadow_or_fp32_cmp', 'texcoord_math', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c7, -0.0187293, 0.074261, 1.57073, 0.63662
def c8, 2, -1, 1, -0.212114
def c9, -1, -1, -2, 0.00391389
def c10, -2, 3.14159, 0.159155, 1
def c11, 0.5, 0.25, 0, 0
def c12, 0, 0, 1, 0.21
dcl t0.xyz
dcl t1.xyz
dcl t3.xy
dcl_2d s0
dcl_2d s1
dcl_2d s2
texld r0, t0, s0
texld r1, t0, s1
mad r0, r0, c8.x, c8.y
dp4 r2.w, r0, c0
mad r1, r1, c8.x, c8.y
dp4 r2.x, r1, c1
add r2.x, r2.w, r2.x
add r2.x, r2.x, c6.x
dp4 r2.w, r0, c2
dp4 r0.x, r0, c4
dp4 r0.y, r1, c3
dp4 r0.z, r1, c5
add r2.w, r2.w, r0.y
add r2.z, r2.w, c6.y
add r2.w, r0.x, r0.z
add r2.y, r2.w, c6.z
mad r0.xyz, r2, c9.w, c9
mad r0.xyz, r0, c12.w, c12
nrm r1.xyz, t1
dp3 r0.w, -r1, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r1
dp2add r0.w, r0, r0, c12.x
rsq r0.w, r0.w
mul r0.xy, r0, r0.w
dp2add r0.w, t3, r0, c12.x
abs r1.x, r0.w
cmp r0.w, r0.w, c12.x, c12.z
mad r1.y, r1.x, c7.x, c7.y
mad r1.y, r1.y, r1.x, c8.w
mad r1.y, r1.y, r1.x, c7.z
add r1.x, -r1.x, c8.z
rsq r1.x, r1.x
rcp r1.x, r1.x
mul r1.x, r1.y, r1.x
mad r1.y, r1.x, c10.x, c10.y
mad r0.w, r1.y, r0.w, r1.x
mul r1.x, r0.w, c10.z
mad r0.w, r0.w, -c10.z, c10.w
mul r2.x, t3.y, c8.y
mul r2.y, t3.x, c8.z
dp2add r0.x, r2, r0, c12.x
cmp r0.x, r0.x, r1.x, r0.w
cmp r0.w, r0.z, c12.x, c12.z
abs r0.z, r0.z
mad r1.x, r0.z, c7.x, c7.y
mad r1.x, r1.x, r0.z, c8.w
mad r1.x, r1.x, r0.z, c7.z
add r0.z, -r0.z, c8.z
rsq r0.z, r0.z
rcp r0.z, r0.z
mul r0.z, r1.x, r0.z
mad r1.x, r0.z, c10.x, c10.y
mad r0.z, r1.x, r0.w, r0.z
mul r0.y, r0.z, c7.w
texld r0, r0, s2
mul r0.w, r0.w, r0.w
mul r0.w, r0.w, r0.w
mad r0.w, r0.w, c11.x, c11.y
mul r0.xyz, r0, r0.w
mov r0.w, t0.z
mov oC0, r0
