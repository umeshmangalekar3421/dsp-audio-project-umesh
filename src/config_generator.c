#include <stdio.h>
#include <stdint.h>

#include "audio_config.h"
#include "config.h"
#include "config_generator.h"
#include "checksum.h"

/* ============================================================
 * ENCRYPTION ROUTINE (Symmetric Multi-Stage Cipher)
 * ============================================================ */

static void transform_data(uint16_t *data, size_t num_words)
{
    uint16_t key = 0xA5F3;

    for (size_t i = 0; i < num_words; i++)
    {
        // 1. Dynamic Key Evolution / Block Counter
        uint16_t current_key = key ^ (uint16_t)(i * 0x1337);

        // 2. Cipher XOR Stage
        data[i] ^= current_key;

        // 3. Byte Swap / Bit Scrambling Stage
        uint16_t low_byte = data[i] & 0x00FF;
        uint16_t high_byte = data[i] >> 8;
        data[i] = (low_byte << 8) | high_byte;
    }
}

static void encrypt_data(uint16_t *data, size_t num_words)
{
    transform_data(data, num_words);
}

/* ============================================================
 * GENERATE ENCRYPTED CONFIGURATION FILE
 * ============================================================ */

int generate_config(void)
{
    audio_config_t config = {0};

    /* Enable Flags */
    config.enable_eq      = ENABLE_EQ;
    config.enable_delay   = ENABLE_DELAY;
    config.enable_limiter = ENABLE_LIMITER;

    /* Master Gain */
    config.global_gain_db = GLOBAL_GAIN_DB;

    /* Equalizer Gains */
    config.low_gain_db  = LOW_GAIN_DB;
    config.mid_gain_db  = MID_GAIN_DB;
    config.high_gain_db = HIGH_GAIN_DB;

    /* Delay */
    config.delay_seconds = DELAY_SECONDS;

    /* Limiter */
    config.limiter_threshold = LIMITER_THRESHOLD;

    /* Low Pass Biquad Coefficients */
    config.low_pass.s1.coeffs[0] = LP_S1_B0;
    config.low_pass.s1.coeffs[1] = LP_S1_B1;
    config.low_pass.s1.coeffs[2] = LP_S1_B2;
    config.low_pass.s1.coeffs[3] = LP_S1_A1;
    config.low_pass.s1.coeffs[4] = LP_S1_A2;

    config.low_pass.s2.coeffs[0] = LP_S2_B0;
    config.low_pass.s2.coeffs[1] = LP_S2_B1;
    config.low_pass.s2.coeffs[2] = LP_S2_B2;
    config.low_pass.s2.coeffs[3] = LP_S2_A1;
    config.low_pass.s2.coeffs[4] = LP_S2_A2;

    /* Band Pass Biquad Coefficients */
    config.band_pass.s1.coeffs[0] = BP_S1_B0;
    config.band_pass.s1.coeffs[1] = BP_S1_B1;
    config.band_pass.s1.coeffs[2] = BP_S1_B2;
    config.band_pass.s1.coeffs[3] = BP_S1_A1;
    config.band_pass.s1.coeffs[4] = BP_S1_A2;

    config.band_pass.s2.coeffs[0] = BP_S2_B0;
    config.band_pass.s2.coeffs[1] = BP_S2_B1;
    config.band_pass.s2.coeffs[2] = BP_S2_B2;
    config.band_pass.s2.coeffs[3] = BP_S2_A1;
    config.band_pass.s2.coeffs[4] = BP_S2_A2;

    /* High Pass Biquad Coefficients */
    config.high_pass.s1.coeffs[0] = HP_S1_B0;
    config.high_pass.s1.coeffs[1] = HP_S1_B1;
    config.high_pass.s1.coeffs[2] = HP_S1_B2;
    config.high_pass.s1.coeffs[3] = HP_S1_A1;
    config.high_pass.s1.coeffs[4] = HP_S1_A2;

    config.high_pass.s2.coeffs[0] = HP_S2_B0;
    config.high_pass.s2.coeffs[1] = HP_S2_B1;
    config.high_pass.s2.coeffs[2] = HP_S2_B2;
    config.high_pass.s2.coeffs[3] = HP_S2_A1;
    config.high_pass.s2.coeffs[4] = HP_S2_A2;

    /* Encrypt Payload */
    encrypt_data((uint16_t *)&config,
                 sizeof(audio_config_t) / sizeof(uint16_t));

    uint32_t checksum =
        calculate_checksum((uint8_t *)&config,
                           sizeof(audio_config_t));

    /* Write Output Binary File */
    FILE *fp = fopen("config.bin", "wb");
    if (fp == NULL)
    {
        printf("Error creating config.bin\n");
        return -1;
    }

    fwrite(&config, sizeof(audio_config_t), 1, fp);
    fwrite(&checksum, sizeof(uint32_t), 1, fp);
    fclose(fp);

    printf("Encrypted config.bin generated successfully.\n");
    return 0;
}