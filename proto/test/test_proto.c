/* Native unit tests for the ControlGrid protocol library. Run with CTest. */
#include "controlgrid/cg_proto.h"

#include <stdio.h>
#include <string.h>

static int g_failures;
static int g_checks;

#define CHECK(cond)                                                        \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(cond)) {                                                     \
            g_failures++;                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

/* Feed a buffer; return the result of the last byte and the count of frames seen. */
static cg_rx_result_t feed_all(cg_parser_t *p, const uint8_t *b, size_t n,
                               cg_frame_t *out, int *frames, int *crc_errors)
{
    cg_rx_result_t r = CG_RX_NONE;
    for (size_t i = 0; i < n; i++) {
        r = cg_parser_feed(p, b[i], out);
        if (r == CG_RX_FRAME && frames) (*frames)++;
        if (r == CG_RX_CRC_ERROR && crc_errors) (*crc_errors)++;
    }
    return r;
}

static void test_crc_check_value(void)
{
    /* CRC-16/CCITT-FALSE standard check value */
    const uint8_t s[] = "123456789";
    CHECK(cg_crc16(s, 9) == 0x29B1u);
    /* Incremental update matches one-shot */
    uint16_t c = cg_crc16_update(CG_CRC16_INIT, s, 4);
    c = cg_crc16_update(c, s + 4, 5);
    CHECK(c == 0x29B1u);
}

static void test_std_round_trip(void)
{
    uint8_t buf[CG_FRAME_MAX];
    const uint8_t pl[] = {0x12, 0x34, 0x56};
    size_t n = cg_frame_build(buf, sizeof buf, 0x07, CG_ADDR_HOST, 42,
                              CG_CMD_FADER_SET_TARGET, pl, sizeof pl);
    CHECK(n == CG_STD_OVERHEAD + 3);
    CHECK(buf[0] == CG_SYNC_STD);

    /* CRC is little-endian over DST..PAYLOAD */
    uint16_t crc = cg_crc16(&buf[1], 5 + 3);
    CHECK(buf[n - 2] == (uint8_t)(crc & 0xFF));
    CHECK(buf[n - 1] == (uint8_t)(crc >> 8));

    cg_parser_t p;
    cg_frame_t f;
    int frames = 0;
    cg_parser_reset(&p);
    cg_rx_result_t r = feed_all(&p, buf, n, &f, &frames, NULL);
    CHECK(r == CG_RX_FRAME);
    CHECK(frames == 1);
    CHECK(f.kind == CG_FRAME_STD);
    CHECK(f.dst == 0x07 && f.src == CG_ADDR_HOST && f.seq == 42);
    CHECK(f.cmd == CG_CMD_FADER_SET_TARGET && f.len == 3);
    CHECK(memcmp(f.payload, pl, 3) == 0);
}

static void test_compact_round_trip(void)
{
    uint8_t buf[CG_FRAME_MAX];
    const uint8_t pl[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}; /* fader POLL size */
    size_t n = cg_compact_build(buf, sizeof buf, 0x03, pl, sizeof pl);
    CHECK(n == 15); /* 5 + 10, as budgeted in the spec */

    cg_parser_t p;
    cg_frame_t f;
    cg_parser_reset(&p);
    CHECK(feed_all(&p, buf, n, &f, NULL, NULL) == CG_RX_FRAME);
    CHECK(f.kind == CG_FRAME_COMPACT && f.src == 0x03 && f.len == 10);
    CHECK(memcmp(f.payload, pl, 10) == 0);
}

static void test_crc_error_detected(void)
{
    uint8_t buf[CG_FRAME_MAX];
    size_t n = cg_frame_build(buf, sizeof buf, 1, CG_ADDR_HOST, 0, CG_CMD_PING,
                              NULL, 0);
    buf[3] ^= 0x01; /* corrupt SEQ */
    cg_parser_t p;
    cg_frame_t f;
    int frames = 0, errs = 0;
    cg_parser_reset(&p);
    feed_all(&p, buf, n, &f, &frames, &errs);
    CHECK(frames == 0 && errs == 1);
}

static void test_garbage_before_sync(void)
{
    uint8_t buf[4 + CG_FRAME_MAX] = {0x00, 0x13, 0xFF, 0x42};
    size_t n = cg_frame_build(buf + 4, sizeof buf - 4, 2, CG_ADDR_HOST, 1,
                              CG_CMD_POLL, NULL, 0);
    cg_parser_t p;
    cg_frame_t f;
    int frames = 0;
    cg_parser_reset(&p);
    feed_all(&p, buf, 4 + n, &f, &frames, NULL);
    CHECK(frames == 1 && f.dst == 2 && f.cmd == CG_CMD_POLL);
}

static void test_bad_len_resyncs(void)
{
    /* A header claiming LEN = 200, then a good frame. */
    uint8_t stream[6 + CG_FRAME_MAX] = {CG_SYNC_STD, 1, 2, 3, 4, 200};
    size_t n = cg_frame_build(stream + 6, sizeof stream - 6, 9, CG_ADDR_HOST,
                              7, CG_CMD_PING, NULL, 0);
    cg_parser_t p;
    cg_frame_t f;
    int frames = 0;
    cg_parser_reset(&p);
    feed_all(&p, stream, 6 + n, &f, &frames, NULL);
    CHECK(frames == 1 && f.dst == 9 && f.seq == 7);
}

static void test_back_to_back_frames(void)
{
    /* Chained POLL_RANGE replies arrive with no gap the parser can rely on. */
    uint8_t stream[3 * CG_FRAME_MAX];
    size_t n = 0;
    const uint8_t pl[2] = {0xAB, 0xCD};
    for (uint8_t a = 0; a < 3; a++) {
        n += cg_compact_build(stream + n, sizeof stream - n, a, pl, 2);
    }
    cg_parser_t p;
    cg_frame_t f;
    int frames = 0;
    cg_parser_reset(&p);
    feed_all(&p, stream, n, &f, &frames, NULL);
    CHECK(frames == 3 && f.src == 2);
}

static void test_limits(void)
{
    uint8_t buf[CG_FRAME_MAX];
    uint8_t pl[CG_MAX_PAYLOAD + 1];
    memset(pl, 0x55, sizeof pl);
    CHECK(cg_frame_build(buf, sizeof buf, 1, 2, 3, 4, pl, CG_MAX_PAYLOAD) == CG_FRAME_MAX);
    CHECK(cg_frame_build(buf, sizeof buf, 1, 2, 3, 4, pl, CG_MAX_PAYLOAD + 1) == 0);
    CHECK(cg_frame_build(buf, CG_FRAME_MAX - 1, 1, 2, 3, 4, pl, CG_MAX_PAYLOAD) == 0);
    CHECK(cg_frame_build(buf, sizeof buf, 1, 2, 3, 4, NULL, 1) == 0);
    CHECK(cg_frame_build(buf, sizeof buf, 1, 2, 3, 4, NULL, 0) == CG_STD_OVERHEAD);

    /* Max-size frame parses */
    size_t n = cg_frame_build(buf, sizeof buf, 1, 2, 3, 4, pl, CG_MAX_PAYLOAD);
    cg_parser_t p;
    cg_frame_t f;
    cg_parser_reset(&p);
    CHECK(feed_all(&p, buf, n, &f, NULL, NULL) == CG_RX_FRAME);
    CHECK(f.len == CG_MAX_PAYLOAD);
}

int main(void)
{
    test_crc_check_value();
    test_std_round_trip();
    test_compact_round_trip();
    test_crc_error_detected();
    test_garbage_before_sync();
    test_bad_len_resyncs();
    test_back_to_back_frames();
    test_limits();

    printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
