#pragma once
// Two handhelds linked by radio: the part that does not know about the radio.
// Portable C, no allocation, no locks: call everything from the emulation task. The owner supplies
// send/now/wait and hands received packets to link_receive() (normally from inside wait and poll).
// Rules and sources: docs/lafvin/link.md. PC test: tools/tests/link/.

#include <stdbool.h>
#include <stdint.h>

#define LINK_VERSION 1
#define LINK_MAX_PACKET 200 // under ESP-NOW v1's 250 bytes, which is what ESP-IDF 5.3 offers
#define LINK_MAX_TEXT 160
#define LINK_HISTORY 32  // pad ring, power of two
#define LINK_MAX_DELAY 6 // frames

typedef enum
{
    LINK_KIND_PADS = 1,  // same game on both kits, each kit runs it, only the buttons travel
    LINK_KIND_CABLE = 2, // each kit runs its own Game Boy, the serial bytes travel
    LINK_KIND_TEXT = 3,  // short messages only
} link_kind_t;

typedef enum
{
    LINK_SEARCHING,
    LINK_CONNECTED,
    LINK_WRONG_GAME, // the other kit runs a different game (pads only)
    LINK_LOST,
} link_state_t;

typedef struct
{
    void *ctx;
    void (*send)(void *ctx, const void *data, int len); // may lose, repeat or reorder packets
    uint32_t (*now_us)(void *ctx);                      // may wrap
    void (*wait)(void *ctx, uint32_t us); // returns early once link_receive() has been called
} link_io_t;

typedef struct
{
    link_io_t io;
    link_kind_t kind;
    link_state_t state;
    uint32_t nonce, peer_nonce, game_id;
    uint16_t session;
    uint8_t player; // 0 or 1, valid once connected
    uint8_t delay;  // frames between a button press and its use, set by player 0
    uint32_t last_rx, last_hello;

    // Pads
    uint16_t pads[2][LINK_HISTORY]; // [0] ours, [1] theirs
    uint32_t frame;                 // next frame to be run
    uint32_t local_next, remote_next; // first frame we have no pad for
    uint32_t remote_ack;            // first of our frames the other side has not confirmed
    uint32_t hashes[LINK_HISTORY];  // our state after each frame
    uint32_t hash_next;
    uint32_t peer_hash_frame, peer_hash;
    bool desync;

    // Cable, sending side. tx[0] is the byte on its way, tx[1] the one before it.
    struct { uint8_t seq, byte; uint16_t gap; bool open; } tx[2]; // open = delivery not confirmed
    uint8_t tx_reply;
    bool tx_answered;
    uint32_t tx_clock, tx_sent;
    uint8_t offer_seq, offer_byte, offer_rev; // what the listener has ready for its next byte
    bool offer_any;
    // Cable, answering side
    uint8_t rx_seq, rx_byte, rx_reply;
    bool rx_waiting, rx_any;
    uint32_t rx_due, rx_clock;
    uint8_t listen_rev;

    // Text
    uint8_t text_id, text_len, text_tries;
    bool text_waiting;
    uint32_t text_sent;
    char text_out[LINK_MAX_TEXT];
    uint8_t text_seen;
    bool text_any, text_new;
    char text_in[LINK_MAX_TEXT + 1];

    struct
    {
        uint32_t sent, received, ignored, resent, stalls, stall_us, worst_stall_us;
    } stats;
} link_t;

// nonce: any random non-zero number. The kit with the lower one becomes player 1.
void link_init(link_t *l, const link_io_t *io, link_kind_t kind, uint32_t game_id, uint32_t nonce, int delay);
// Call regularly (once a frame is enough): looks for the other kit and resends text.
link_state_t link_poll(link_t *l);
void link_receive(link_t *l, const void *data, int len);
void link_close(link_t *l);

// Pads: push once per frame, then pull until it returns true. false = the other kit has been silent
// for timeout_us; show a message and pull again, or give up. out[0] is player 1.
void link_pads_push(link_t *l, uint16_t pad);
bool link_pads_pull(link_t *l, uint16_t out[2], uint32_t timeout_us);
// Give it a checksum of the emulated memory after each frame; l->desync is set when the kits differ.
void link_pads_hash(link_t *l, uint32_t hash);

// Cable. The clock is emulated time in any unit, gap_max the longest gap worth keeping.
void link_cable_start(link_t *l, uint8_t out, uint32_t clock, uint16_t gap_max);
int link_cable_finish(link_t *l, uint32_t timeout_us); // the answer, or -1 (and LINK_LOST) without one
void link_cable_listen(link_t *l, uint8_t out); // our Game Boy waits for a byte and has this one ready
bool link_cable_incoming(link_t *l, uint32_t clock, uint8_t *in);
void link_cable_reply(link_t *l, uint32_t clock, uint8_t out);

// Text
bool link_text_send(link_t *l, const char *text); // false while one is still on its way
const char *link_text_get(link_t *l);             // NULL when nothing new
