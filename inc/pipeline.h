#ifndef PIPELINE_H
#define PIPELINE_H

#include <stdint.h>
#include "common_types.h"
#include "equalizer.h"
#include "gain.h"
#include "delay.h"
#include "limiter.h"

#define BLOCK_SIZE 256

// ==========================================
// USER DSP CONFIGURATION PARAMETERS
// ==========================================
static const float USER_DELAY_SECONDS     = 0.5f;
static const float USER_LIMITER_THRESHOLD = 0.8f;
static const float USER_LINEAR_GAIN       = 1.5f;

static const eq_gain_config_t DEFAULT_EQ_GAIN_CFG = {
    .low_gain_db  = -2.0f,
    .mid_gain_db  = 3.0f,
    .high_gain_db = 1.0f
};

static const low_pass_config_t DEFAULT_LP_CONFIG = {
    .s1 = {0.00312629f, 0.00625258f, 0.00312629f, -1.79158896f, 0.80409412f},
    .s2 = {0.00331660f, 0.00663319f, 0.00331660f, -1.90064888f, 0.91391527f}
};

static const band_pass_config_t DEFAULT_BP_CONFIG = {
    .s1 = {0.12491506f, 0.00000000f, -0.12491506f, -1.66451047f, 0.75016988f},
    .s2 = {0.05582542f, 0.00000000f, -0.05582542f, -1.79592677f, 0.88834915f}
};

static const high_pass_config_t DEFAULT_HP_CONFIG = {
    .s1 = {0.51627979f, -1.03255959f, 0.51627979f, -0.85540037f, 0.20971880f},
    .s2 = {0.67177700f, -1.34355400f, 0.67177700f, -1.11303657f, 0.57407142f}
};
// ==========================================

typedef struct {
    STATUS st_lp;
    STATUS st_bp;
    STATUS st_hp;
    STATUS st_gn;
    STATUS st_dl;
    STATUS st_lm;
    STATUS st_eq;
    STATUS st_eg;
} pipeline_init_status_t;

typedef struct {
    uint8_t enable_bypass;
    uint8_t enable_mute;
    uint8_t enable_eq;
    uint8_t enable_delay;
    uint8_t enable_limiter;
    uint8_t enable_gain;

    low_pass_hdl_t   lp_hdl;
    band_pass_hdl_t  bp_hdl;
    high_pass_hdl_t  hp_hdl;
    gain_hdl_t       gain_hdl;
    delay_hdl_t      delay_hdl;
    limiter_hdl_t    limiter_hdl;
    equalizer_hdl_t  eq_hdl;
    eq_gain_hdl_t    eq_gain_hdl;
} pipeline_hdl_t;

STATUS pipeline_open(uint32_t *pui32Size);
STATUS pipeline_init(pipeline_hdl_t *phdl, pipeline_init_status_t *psOutStatus);
STATUS pipeline_run_file(pipeline_hdl_t *phdl);
STATUS pipeline_close(pipeline_hdl_t *phdl);

#endif