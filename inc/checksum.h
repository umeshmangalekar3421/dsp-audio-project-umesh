#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================
 * CHECKSUM CALCULATION
 * Computes a 32-bit summation checksum over a byte buffer.
 * ============================================================ */
uint32_t calculate_checksum(const uint8_t *data, size_t length);

#endif /* CHECKSUM_H */