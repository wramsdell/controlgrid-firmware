/*
 * ControlGrid RS-485 bus protocol: constants, frame build and parse.
 *
 * Portable C11. No hardware access, no dynamic memory, safe to call from an ISR.
 * Values follow the "ControlGrid RS-485 Bus Protocol" spec; codes marked
 * proposed there are proposed here too.
 */
#ifndef CONTROLGRID_CG_PROTO_H
#define CONTROLGRID_CG_PROTO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Addressing ---------------------------------------------------------- */
#define CG_ADDR_DEVICE_MIN   0x00u
#define CG_ADDR_DEVICE_MAX   0xFDu
#define CG_ADDR_HOST         0xFEu
#define CG_ADDR_BROADCAST    0xFFu
#define CG_ADDR_UNASSIGNED   0xFFu /* SRC used by a device with no address yet */

/* ---- Framing ------------------------------------------------------------- */
#define CG_SYNC_STD          0xA5u /* standard frame */
#define CG_SYNC_COMPACT      0x5Au /* compact POLL_RANGE response */

#define CG_MAX_PAYLOAD       64u
#define CG_STD_HEADER        6u   /* SYNC DST SRC SEQ CMD LEN */
#define CG_COMPACT_HEADER    3u   /* SYNC SRC LEN */
#define CG_CRC_SIZE          2u
#define CG_STD_OVERHEAD      (CG_STD_HEADER + CG_CRC_SIZE)          /* 8 */
#define CG_COMPACT_OVERHEAD  (CG_COMPACT_HEADER + CG_CRC_SIZE)      /* 5 */
#define CG_FRAME_MAX         (CG_STD_OVERHEAD + CG_MAX_PAYLOAD)     /* 72 */

#define CG_CMD_RESPONSE      0x80u /* bit 7 of CMD marks a response */

/* ---- Commands ------------------------------------------------------------ */
enum cg_cmd {
    /* Common */
    CG_CMD_PING              = 0x01,
    CG_CMD_GET_INFO          = 0x02,
    CG_CMD_POLL              = 0x03,
    CG_CMD_IDENTIFY          = 0x04,
    CG_CMD_RESET             = 0x05,
    CG_CMD_CLEAR_FAULTS      = 0x06,
    CG_CMD_ENTER_BOOTLOADER  = 0x07,
    CG_CMD_POLL_RANGE        = 0x08,
    /* Enumeration */
    CG_CMD_ENUM_RESET        = 0x10,
    CG_CMD_ENUM_START        = 0x11,
    CG_CMD_ENUM_ANNOUNCE     = 0x12,
    CG_CMD_ENUM_DONE         = 0x13,
    CG_CMD_ASSIGN_BY_UID     = 0x14,
    /* Bus-wide */
    CG_CMD_MOTOR_DISABLE_ALL = 0x20,
    CG_CMD_MOTOR_ENABLE_ALL  = 0x21,
    CG_CMD_SYNC_LATCH        = 0x22,
    /* Fader */
    CG_CMD_FADER_SET_TARGET      = 0x40,
    CG_CMD_FADER_SET_MODE        = 0x41,
    CG_CMD_FADER_LOAD_PROFILE    = 0x42,
    CG_CMD_FADER_COMMIT_PROFILE  = 0x43,
    CG_CMD_FADER_SET_CATCH       = 0x44,
    CG_CMD_FADER_SET_FORCE_LIMIT = 0x45
};

/* Response status, payload byte 0 of every response */
enum cg_status {
    CG_STATUS_OK            = 0,
    CG_STATUS_BAD_LENGTH    = 1,
    CG_STATUS_UNKNOWN_CMD   = 2,
    CG_STATUS_BUSY          = 3,
    CG_STATUS_INVALID_STATE = 4
};

/* Device types, ENUM_ANNOUNCE payload byte 0 */
enum cg_device_type {
    CG_DEV_FADER     = 0x01,
    CG_DEV_ENCODER   = 0x02,
    CG_DEV_BUTTONS   = 0x03,
    CG_DEV_BLDC_KNOB = 0x04
};

/* ---- CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection) -------- */
#define CG_CRC16_INIT 0xFFFFu
uint16_t cg_crc16_update(uint16_t crc, const uint8_t *data, size_t len);
uint16_t cg_crc16(const uint8_t *data, size_t len);

/* ---- Frame building ------------------------------------------------------ */
/* Returns the frame length written to buf, or 0 if len > CG_MAX_PAYLOAD,
 * cap is too small, or payload is NULL with len > 0. */
size_t cg_frame_build(uint8_t *buf, size_t cap, uint8_t dst, uint8_t src,
                      uint8_t seq, uint8_t cmd, const uint8_t *payload,
                      uint8_t len);

size_t cg_compact_build(uint8_t *buf, size_t cap, uint8_t src,
                        const uint8_t *payload, uint8_t len);

/* ---- Frame parsing ------------------------------------------------------- */
typedef enum {
    CG_FRAME_STD     = 0,
    CG_FRAME_COMPACT = 1
} cg_frame_kind_t;

typedef struct {
    cg_frame_kind_t kind;
    uint8_t dst;   /* standard frames only */
    uint8_t src;
    uint8_t seq;   /* standard frames only */
    uint8_t cmd;   /* standard frames only */
    uint8_t len;
    const uint8_t *payload; /* points into the parser; valid until the next feed */
} cg_frame_t;

typedef enum {
    CG_RX_NONE = 0,   /* byte consumed, no complete frame yet */
    CG_RX_FRAME,      /* *out holds a frame with a valid CRC */
    CG_RX_CRC_ERROR   /* a complete frame failed its CRC and was dropped */
} cg_rx_result_t;

typedef struct {
    uint8_t buf[CG_FRAME_MAX];
    uint8_t idx;
    uint8_t need;
    uint8_t compact;
} cg_parser_t;

/* Call at start-up and whenever the line has been idle for 2 characters or more. */
void cg_parser_reset(cg_parser_t *p);

/* Feed one received byte. Bytes before a sync byte are skipped; a LEN above
 * CG_MAX_PAYLOAD drops the frame and the parser waits for the next sync. */
cg_rx_result_t cg_parser_feed(cg_parser_t *p, uint8_t byte, cg_frame_t *out);

#ifdef __cplusplus
}
#endif

#endif /* CONTROLGRID_CG_PROTO_H */
