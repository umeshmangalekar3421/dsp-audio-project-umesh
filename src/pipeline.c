#include "pipeline.h"
#include <stdio.h>
#include <string.h>
#include <math.h> 
#include <sndfile.h>

STATUS pipeline_open(uint32_t *pui32Size) {
    if (pui32Size == NULL) return STATUS_NOT_OK;
    *pui32Size = sizeof(pipeline_hdl_t);
    return STATUS_OK;
}

STATUS pipeline_init(pipeline_hdl_t *phdl, pipeline_init_status_t *psOutStatus) {
    if (phdl == NULL || psOutStatus == NULL) return STATUS_NOT_OK;

    // 1. Math calculation executed at runtime using the header constant
    float master_gain_db = 20.0f * log10f(USER_LINEAR_GAIN);

    // 2. Load configurations dynamically from the header file definitions
    eq_gain_config_t   eq_gain_cfg = DEFAULT_EQ_GAIN_CFG;
    low_pass_config_t  lp_config   = DEFAULT_LP_CONFIG;
    band_pass_config_t bp_config   = DEFAULT_BP_CONFIG;
    high_pass_config_t hp_config   = DEFAULT_HP_CONFIG;

    equalizer_config_t eq_config = {
        .low  = lp_config,
        .mid  = bp_config,
        .high = hp_config
    };

    gain_config_t gain_config       = { .gain_db = master_gain_db }; 
    delay_config_t delay_config     = { .delay_seconds = USER_DELAY_SECONDS };
    limiter_config_t limiter_config = { .fThreshold = USER_LIMITER_THRESHOLD };

    uint32_t size;

    low_pass_open(&size);
    psOutStatus->st_lp = low_pass_init(&phdl->lp_hdl, &lp_config);

    band_pass_open(&size);
    psOutStatus->st_bp = band_pass_init(&phdl->bp_hdl, &bp_config);

    high_pass_open(&size);
    psOutStatus->st_hp = high_pass_init(&phdl->hp_hdl, &hp_config);

    gain_open(&size);
    psOutStatus->st_gn = gain_init(&phdl->gain_hdl, &gain_config);

    delay_open(&size);
    psOutStatus->st_dl = delay_init(&phdl->delay_hdl, &delay_config);

    limiter_open(&size);
    psOutStatus->st_lm = limiter_init(&phdl->limiter_hdl, &limiter_config);

    equalizer_open(&size);
    psOutStatus->st_eq = equalizer_init(&phdl->eq_hdl, &eq_config);

    eq_gain_open(&size);
    psOutStatus->st_eg = eq_gain_init(&phdl->eq_gain_hdl, &eq_gain_cfg);

    if (psOutStatus->st_lp == STATUS_OK && psOutStatus->st_bp == STATUS_OK && 
        psOutStatus->st_hp == STATUS_OK && psOutStatus->st_gn == STATUS_OK && 
        psOutStatus->st_dl == STATUS_OK && psOutStatus->st_lm == STATUS_OK &&
        psOutStatus->st_eq == STATUS_OK && psOutStatus->st_eg == STATUS_OK) 
    {
        return STATUS_OK;
    }
    return STATUS_NOT_OK;
}

STATUS pipeline_run_file(pipeline_hdl_t *phdl) {
    if (phdl == NULL) return STATUS_NOT_OK;

    const char *input_wave_file = "C:\\Users\\Umesh\\Downloads\\Recording.wav";
    const char *output_wave_file = "C:\\Users\\Umesh\\Downloads\\final_test1.wav";

    SF_INFO infile_info = {0};
    SNDFILE *infile = sf_open(input_wave_file, SFM_READ, &infile_info);
    if (infile == NULL) {
        printf(" Could not open input file at: %s\n", input_wave_file);
        return STATUS_NOT_OK;
    }

    SF_INFO outfile_info = infile_info; 
    outfile_info.samplerate = 16000; 

    SNDFILE *outfile = sf_open(output_wave_file, SFM_WRITE, &outfile_info);
    if (outfile == NULL) {
        printf(" Could not create output file at: %s\n", output_wave_file);
        sf_close(infile);
        return STATUS_NOT_OK;
    }

    printf(" Processing wave paths:\n Input: %s\n Output: %s\n", input_wave_file, output_wave_file);

    float input_buffer[BLOCK_SIZE];
    float resampled_buffer[BLOCK_SIZE];
    
    float temp[BLOCK_SIZE];
    float low_out[BLOCK_SIZE];
    float mid_out[BLOCK_SIZE];
    float high_out[BLOCK_SIZE];
    float final_out[BLOCK_SIZE];

    double src_ratio = (double)infile_info.samplerate / 16000.0;
    double sample_index = 0.0;
    sf_count_t read_count = 0;
    uint32_t buffered_samples = 0;

    while (1) {
        if (buffered_samples == 0 || sample_index >= (double)read_count) {
            if (read_count > 0 && sample_index >= (double)read_count) {
                sample_index -= read_count;
            }
            read_count = sf_read_float(infile, input_buffer, BLOCK_SIZE);
            if (read_count <= 0) break; 
            buffered_samples = (uint32_t)read_count;
        }

        uint32_t out_idx = 0;
        while (out_idx < BLOCK_SIZE && sample_index < (double)read_count) {
            uint32_t idx_floor = (uint32_t)sample_index;
            uint32_t idx_ceil = idx_floor + 1;
            float weight = (float)(sample_index - idx_floor);

            float s0 = input_buffer[idx_floor];
            float s1 = (idx_ceil < (uint32_t)read_count) ? input_buffer[idx_ceil] : s0;

            resampled_buffer[out_idx++] = (1.0f - weight) * s0 + weight * s1;
            sample_index += src_ratio;
        }

        if (out_idx == 0) break;

        if (phdl->enable_bypass) {
            for (uint32_t i = 0; i < out_idx; i++) final_out[i] = resampled_buffer[i];
        } 
        else if (phdl->enable_mute) {
            for (uint32_t i = 0; i < out_idx; i++) final_out[i] = 0.0f;
        } 
        else {
            for (uint32_t i = 0; i < out_idx; i++) temp[i] = resampled_buffer[i];

            if (phdl->enable_eq) {
                equalizer_process(&phdl->eq_hdl, temp, low_out, mid_out, high_out, out_idx);
                
                gain_process(&phdl->eq_gain_hdl.low, low_out, low_out, out_idx);
                gain_process(&phdl->eq_gain_hdl.mid, mid_out, mid_out, out_idx);
                gain_process(&phdl->eq_gain_hdl.high, high_out, high_out, out_idx);

                for (uint32_t i = 0; i < out_idx; i++) {
                    temp[i] = low_out[i] + mid_out[i] + high_out[i];
                }
            }

            if (phdl->enable_delay) {
                delay_process(&phdl->delay_hdl, temp, temp, out_idx);
            }

            if (phdl->enable_limiter) {
                limiter_process(&phdl->limiter_hdl, temp, temp, out_idx);
            }

            if (phdl->enable_gain) {
                gain_process(&phdl->gain_hdl, temp, final_out, out_idx);
            } else {
                for (uint32_t i = 0; i < out_idx; i++) final_out[i] = temp[i];
            }
        }
        
        sf_write_float(outfile, final_out, out_idx);
    }

    if (phdl->enable_delay) {
        uint32_t remain = phdl->delay_hdl.delay_samples;
        while (remain > 0) {
            uint32_t block = (remain > BLOCK_SIZE) ? BLOCK_SIZE : remain;
            delay_process(&phdl->delay_hdl, NULL, final_out, block);
            sf_write_float(outfile, final_out, block);
            remain -= block;
        }
    }

    sf_close(infile);
    sf_close(outfile);
    return STATUS_OK;
}

STATUS pipeline_close(pipeline_hdl_t *phdl) {
    if (phdl == NULL) return STATUS_NOT_OK;
    
    low_pass_close(&phdl->lp_hdl);
    band_pass_close(&phdl->bp_hdl);
    high_pass_close(&phdl->hp_hdl);
    gain_close(&phdl->gain_hdl);
    delay_close(&phdl->delay_hdl);
    limiter_close(&phdl->limiter_hdl);
    equalizer_close(&phdl->eq_hdl);
    eq_gain_close(&phdl->eq_gain_hdl);
    
    return STATUS_OK;
}