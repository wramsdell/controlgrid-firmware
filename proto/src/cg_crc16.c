/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection, no final XOR.
 * Bitwise version: small and portable. Targets may later swap in the C0 CRC
 * peripheral or a 256-entry table without changing callers. */
#include "controlgrid/cg_proto.h"

uint16_t cg_crc16_update(uint16_t crc, const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u)
                                  : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

uint16_t cg_crc16(const uint8_t *data, size_t len)
{
    return cg_crc16_update(CG_CRC16_INIT, data, len);
}
