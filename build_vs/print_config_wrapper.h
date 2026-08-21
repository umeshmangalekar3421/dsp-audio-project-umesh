#ifndef PRINT_CONFIG_WRAPPER_H
#define PRINT_CONFIG_WRAPPER_H
#include <stdio.h>
#include <math.h>
#include "audio_config.h"
int (load_config)(audio_config_t *config);
static inline int print_and_load_config(audio_config_t *cfg) {
    int res = (load_config)(cfg);
    if (res == 0) {
        printf("Loaded configuration:\n- enable_eq: %d\n- enable_delay: %d\n- enable_limiter: %d\n- global_gain_linear: %.4f\n- low_gain_linear: %.4f\n- mid_gain_linear: %.4f\n- high_gain_linear: %.4f\n- delay_seconds: %.3f\n- limiter_threshold: %.1f\n\n",
               cfg->enable_eq, cfg->enable_delay, cfg->enable_limiter,
               powf(10.0f, cfg->global_gain_db / 20.0f),
               powf(10.0f, cfg->low_gain_db / 20.0f),
               powf(10.0f, cfg->mid_gain_db / 20.0f),
               powf(10.0f, cfg->high_gain_db / 20.0f),
               cfg->delay_seconds, cfg->limiter_threshold);
    }
    return res;
}
#define load_config print_and_load_config
#endif
