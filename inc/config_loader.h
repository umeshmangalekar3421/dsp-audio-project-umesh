#ifndef CONFIG_LOADER_H
#define CONFIG_LOADER_H

#include "audio_config.h"

/* ============================================================
 * CONFIGURATION LOADER
 * ============================================================
 * Loads, validates via checksum, and decrypts the encrypted 
 * audio configuration file (config.bin).
 *
 * Parameters:
 *      config -> Pointer to audio_config_t structure where 
 *                decrypted settings will be loaded.
 *
 * Returns:
 *       0 -> Success
 *      -1 -> Failure (File I/O error or checksum mismatch)
 * ============================================================ */

int load_config(audio_config_t *config);

#endif /* CONFIG_LOADER_H */