#ifndef FX_FAST_VIEW_H
#define FX_FAST_VIEW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FxConstStamp {
    uint64_t tag;
    uint32_t ver;
    uint32_t _pad;
} FxConstStamp;

typedef struct FxFastStateView {
    void **hotDeviceNative;
    FxConstStamp *vsConstStamp;
    FxConstStamp *psConstStamp;
    float *vsConstF;
    uint8_t *vsConstValid;
    uint64_t *vsDirtyMask;
    float *psConstF;
    uint8_t *psConstValid;
    uint64_t *psDirtyMask;
    uint32_t *boundTex;
    uint8_t *boundTexValid;
    uint32_t *vsStateEpoch;
    uint32_t *psStateEpoch;
    uint16_t *extSampDirtyMask;
    uint32_t (*sampState)[32];
    uint8_t (*sampValid)[32];
    uint32_t *sampDirty;
    uint16_t *sampDirtyMask;
    uint32_t *sampGen;
    uint32_t *renderState;
    uint8_t *rsValid;
    uint64_t *rsDirtyMask;
    uint32_t *boundVS;
    uint8_t *boundVSValid;
    uint8_t *vsDirty;
    void **boundVSNat;
    uint32_t *boundPS;
    uint8_t *boundPSValid;
    uint8_t *psDirty;
    void **boundPSNat;
    uint32_t *ch_m94;
    uint32_t *ch_m109;
    uint32_t *ch_m65;
    uint32_t *ch_m69;
} FxFastStateView;

const FxFastStateView *ps_fx_get_fast_state_view(void);

#ifdef __cplusplus
}
#endif

#endif
