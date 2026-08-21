#include "checksum.h"

uint32_t calculate_checksum(const uint8_t *data, size_t length)
{
    uint32_t checksum = 0;

    for (size_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }

    return checksum;
}