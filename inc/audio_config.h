#ifndef AUDIO_CONFIG_H
#define AUDIO_CONFIG_H

/* ============================================================
 * BIQUAD COEFFICIENT STRUCTURE
 * Stores one biquad section: { b0, b1, b2, a1, a2 }
 * ============================================================ */
typedef struct
{
    float coeffs[5];
} biquad_coeffs_t;

/* ============================================================
 * CASCADED BIQUAD FILTER
 * Each filter consists of two biquad stages.
 * ============================================================ */
typedef struct
{
    biquad_coeffs_t s1;
    biquad_coeffs_t s2;
} biquad_filter_config_t;

/* ============================================================
 * COMPLETE AUDIO CONFIGURATION
 * Encrypted/decrypted binary payload structure
 * ============================================================ */
typedef struct
{
    /* Enable Flags */
    int enable_eq;
    int enable_delay;
    int enable_limiter;

    /* Master Gain */
    float global_gain_db;

    /* Equalizer Gains */
    float low_gain_db;
    float mid_gain_db;
    float high_gain_db;

    /* Delay */
    float delay_seconds;

    /* Limiter */
    float limiter_threshold;

    /* Biquad Filter Coefficients */
    biquad_filter_config_t low_pass;
    biquad_filter_config_t band_pass;
    biquad_filter_config_t high_pass;

} audio_config_t;

#endif /* AUDIO_CONFIG_H */