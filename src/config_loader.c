#include <stdio.h>
#include <stdint.h>

#include "audio_config.h"
#include "config_loader.h"

/* =====================================================
 * 16-bit XOR Decryption
 * ===================================================== */

void decrypt_data(uint16_t *data, size_t num_words)
{
    uint16_t key = 0xA5F3;

    for (size_t i = 0; i < num_words; i++)
    {
        data[i] ^= key;
    }
}

/* =====================================================
 * Load + Decrypt Configuration
 * ===================================================== */

int config_load(audio_config_t *config)
{
    // Fallback if the macro wasn't set by CMake for some reason
#ifndef CONFIG_FILE_PATH
    #define CONFIG_FILE_PATH "config.bin"
#endif

    // Open file using the absolute macro injected via CMakeLists.txt
    FILE *fp = fopen(CONFIG_FILE_PATH, "rb");

    if (fp == NULL)
    {
        // Helpful diagnostic printing for debugging paths inside VS2022
        printf("[ERROR] Could not open config file at path: %s\n", CONFIG_FILE_PATH);
        return -1;
    }

    fread(config,
          sizeof(audio_config_t),
          1,
          fp);

    fclose(fp);

    decrypt_data((uint16_t *)config,
                 sizeof(audio_config_t) / sizeof(uint16_t));

    return 0;
}