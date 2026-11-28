/* ControlGrid frame build and byte-wise parse. See cg_proto.h. */
#include "controlgrid/cg_proto.h"

#include <string.h>

static void put_crc(uint8_t *buf, size_t crc_start, size_t crc_end)
{
    uint16_t crc = cg_crc16(&buf[crc_start], crc_end - crc_start);
    buf[crc_end]     = (uint8_t)(crc & 0xFFu); /* little-endian */
    buf[crc_end + 1] = (uint8_t)(crc >> 8);
}

size_t cg_frame_build(uint8_t *buf, size_t cap, uint8_t dst, uint8_t src,
                      uint8_t seq, uint8_t cmd, const uint8_t *payload,
                      uint8_t len)
{
    size_t total = (size_t)CG_STD_OVERHEAD + len;
    if (buf == NULL || len > CG_MAX_PAYLOAD || cap < total ||
        (len > 0 && payload == NULL)) {
        return 0;
    }
    buf[0] = CG_SYNC_STD;
    buf[1] = dst;
    buf[2] = src;
    buf[3] = seq;
    buf[4] = cmd;
    buf[5] = len;
    if (len > 0) {
        memcpy(&buf[CG_STD_HEADER], payload, len);
    }
    put_crc(buf, 1, CG_STD_HEADER + (size_t)len); /* CRC over DST..PAYLOAD */
    return total;
}

size_t cg_compact_build(uint8_t *buf, size_t cap, uint8_t src,
                        const uint8_t *payload, uint8_t len)
{
    size_t total = (size_t)CG_COMPACT_OVERHEAD + len;
    if (buf == NULL || len > CG_MAX_PAYLOAD || cap < total ||
        (len > 0 && payload == NULL)) {
        return 0;
    }
    buf[0] = CG_SYNC_COMPACT;
    buf[1] = src;
    buf[2] = len;
    if (len > 0) {
        memcpy(&buf[CG_COMPACT_HEADER], payload, len);
    }
    put_crc(buf, 1, CG_COMPACT_HEADER + (size_t)len); /* CRC over SRC..PAYLOAD */
    return total;
}

void cg_parser_reset(cg_parser_t *p)
{
    p->idx = 0;
    p->need = 0;
    p->compact = 0;
}

cg_rx_result_t cg_parser_feed(cg_parser_t *p, uint8_t byte, cg_frame_t *out)
{
    if (p->idx == 0) {
        if (byte == CG_SYNC_STD) {
            p->compact = 0;
        } else if (byte == CG_SYNC_COMPACT) {
            p->compact = 1;
        } else {
            return CG_RX_NONE; /* hunting for sync */
        }
        p->buf[0] = byte;
        p->idx = 1;
        p->need = 0;
        return CG_RX_NONE;
    }

    p->buf[p->idx++] = byte;

    if (p->need == 0) {
        uint8_t hdr = p->compact ? CG_COMPACT_HEADER : CG_STD_HEADER;
        if (p->idx < hdr) {
            return CG_RX_NONE;
        }
        uint8_t len = p->buf[hdr - 1];
        if (len > CG_MAX_PAYLOAD) {
            cg_parser_reset(p); /* corrupt LEN: drop, wait for next sync */
            return CG_RX_NONE;
        }
        p->need = (uint8_t)(hdr + len + CG_CRC_SIZE);
    }

    if (p->idx < p->need) {
        return CG_RX_NONE;
    }

    /* Complete frame */
    size_t crc_end = (size_t)p->need - CG_CRC_SIZE;
    uint16_t want = cg_crc16(&p->buf[1], crc_end - 1);
    uint16_t got = (uint16_t)(p->buf[crc_end] | ((uint16_t)p->buf[crc_end + 1] << 8));
    uint8_t compact = p->compact;
    cg_parser_reset(p);

    if (want != got) {
        return CG_RX_CRC_ERROR;
    }

    if (compact) {
        out->kind = CG_FRAME_COMPACT;
        out->dst = 0;
        out->src = p->buf[1];
        out->seq = 0;
        out->cmd = 0;
        out->len = p->buf[2];
        out->payload = &p->buf[CG_COMPACT_HEADER];
    } else {
        out->kind = CG_FRAME_STD;
        out->dst = p->buf[1];
        out->src = p->buf[2];
        out->seq = p->buf[3];
        out->cmd = p->buf[4];
        out->len = p->buf[5];
        out->payload = &p->buf[CG_STD_HEADER];
    }
    return CG_RX_FRAME;
}
