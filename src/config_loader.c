#include <stdio.h>
#include <stdint.h>

#include "config_loader.h"
#include "checksum.h"

#ifndef CONFIG_FILE_PATH
#define CONFIG_FILE_PATH "config.bin"
#endif

/* =====================================================
 * DECRYPTION ROUTINE (Symmetric Multi-Stage Cipher)
 * ===================================================== */
static void transform_data(uint16_t *data, size_t num_words)
{
    uint16_t key = 0xA5F3;

    for (size_t i = 0; i < num_words; i++)
    {
        // 1. Unswap Bytes / Reverse Scrambling Stage
        uint16_t low_byte = data[i] & 0x00FF;
        uint16_t high_byte = data[i] >> 8;
        data[i] = (low_byte << 8) | high_byte;

        // 2. Dynamic Key Evolution / Block Counter
        uint16_t current_key = key ^ (uint16_t)(i * 0x1337);

        // 3. Cipher XOR Stage
        data[i] ^= current_key;
    }
}

static void decrypt_data(uint16_t *data, size_t num_words)
{
    transform_data(data, num_words);
}

/* =====================================================
 * LOAD & VALIDATE CONFIGURATION
 * ===================================================== */
int load_config(audio_config_t *config)
{
    if (config == NULL)
    {
        printf("[ERROR] Invalid configuration pointer.\n");
        return -1;
    }

    FILE *fp = fopen(CONFIG_FILE_PATH, "rb");

    if (fp == NULL)
    {
        printf("[ERROR] Could not open config file at: %s\n", CONFIG_FILE_PATH);
        return -1;
    }

    /* Read encrypted configuration */
    if (fread(config, sizeof(audio_config_t), 1, fp) != 1)
    {
        printf("[ERROR] Failed to read configuration payload.\n");
        fclose(fp);
        return -1;
    }

    /* Read stored checksum */
    uint32_t stored_checksum = 0;
    if (fread(&stored_checksum, sizeof(uint32_t), 1, fp) != 1)
    {
        printf("[ERROR] Failed to read checksum footer.\n");
        fclose(fp);
        return -1;
    }

    fclose(fp);

    /* Calculate checksum of encrypted configuration payload */
    uint32_t calculated_checksum = calculate_checksum((const uint8_t *)config, sizeof(audio_config_t));

    /* Validate checksum */
    if (stored_checksum != calculated_checksum)
    {
        printf("[ERROR] Checksum validation failed! (Stored: 0x%08X, Calculated: 0x%08X)\n",
               stored_checksum, calculated_checksum);
        return -1;
    }

    printf("Checksum validation successful (0x%08X).\n", calculated_checksum);

    /* Decrypt configuration payload */
    decrypt_data((uint16_t *)config, sizeof(audio_config_t) / sizeof(uint16_t));

    return 0;
}