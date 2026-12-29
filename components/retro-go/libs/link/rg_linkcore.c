#include "rg_linkcore.h"

#include <string.h>

#define HELLO_EVERY 100000   // us
#define RESEND_PADS 6000
#define RESEND_CABLE 10000
#define RESEND_TEXT 60000
#define LOST_AFTER 3000000

enum
{
    P_HELLO = 1,
    P_PADS,
    P_CABLE,
    P_CABLE_REPLY,
    P_CABLE_OFFER,
    P_TEXT,
    P_TEXT_ACK,
    P_BYE,
};

// Every packet: 'R' 'L' version type session(2), then the fields below, little endian.
#define HEADER 6

static void put16(uint8_t *p, uint32_t v) { p[0] = v, p[1] = v >> 8; }
static void put32(uint8_t *p, uint32_t v) { put16(p, v), put16(p + 2, v >> 16); }
static uint32_t get16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | get16(p + 2) << 16; }

static uint32_t now(link_t *l) { return l->io.now_us(l->io.ctx); }

static void send_packet(link_t *l, uint8_t type, uint8_t *p, int payload)
{
    p[0] = 'R', p[1] = 'L', p[2] = LINK_VERSION, p[3] = type;
    put16(p + 4, l->session);
    l->stats.sent++;
    l->io.send(l->io.ctx, p, HEADER + payload);
}

static void send_hello(link_t *l)
{
    uint8_t p[HEADER + 14];
    put32(p + 6, l->nonce);
    put32(p + 10, l->peer_nonce);
    put32(p + 14, l->game_id);
    p[18] = l->kind;
    p[19] = l->delay;
    l->last_hello = now(l);
    send_packet(l, P_HELLO, p, 14);
}

static void send_pads(link_t *l)
{
    uint8_t p[LINK_MAX_PACKET];
    int count = l->local_next - l->remote_ack;
    uint32_t hashed = l->hash_next ? l->hash_next - 1 : 0;
    put32(p + 6, l->local_next);
    put32(p + 10, l->remote_next);
    put32(p + 14, l->hash_next); // 0 = no checksum yet
    put32(p + 18, l->hashes[hashed % LINK_HISTORY]);
    p[22] = count;
    for (int i = 0; i < count; i++)
        put16(p + 23 + i * 2, l->pads[0][(l->remote_ack + i) % LINK_HISTORY]);
    send_packet(l, P_PADS, p, 17 + count * 2);
}

static void send_cable(link_t *l)
{
    l->tx_sent = now(l);
    for (int i = 1; i >= 0; i--) // the older one first
    {
        uint8_t p[HEADER + 4] = {[6] = l->tx[i].seq, [7] = l->tx[i].byte};
        put16(p + 8, l->tx[i].gap);
        if (l->tx[i].open)
            send_packet(l, P_CABLE, p, 4);
    }
}

static void send_cable_reply(link_t *l)
{
    uint8_t p[HEADER + 2] = {[6] = l->rx_seq, [7] = l->rx_reply};
    send_packet(l, P_CABLE_REPLY, p, 2);
}

static void send_text(link_t *l)
{
    uint8_t p[LINK_MAX_PACKET];
    p[6] = l->text_id;
    memcpy(p + 7, l->text_out, l->text_len);
    l->text_sent = now(l);
    send_packet(l, P_TEXT, p, 1 + l->text_len);
}

void link_init(link_t *l, const link_io_t *io, link_kind_t kind, uint32_t game_id, uint32_t nonce, int delay)
{
    memset(l, 0, sizeof(*l));
    l->io = *io;
    l->kind = kind;
    l->game_id = game_id;
    l->nonce = nonce;
    l->delay = delay < 1 ? 1 : delay > LINK_MAX_DELAY ? LINK_MAX_DELAY : delay;
    l->last_rx = now(l);
    l->last_hello = now(l) - HELLO_EVERY;
}

static void receive_hello(link_t *l, const uint8_t *p)
{
    uint32_t nonce = get32(p + 6), echo = get32(p + 10);

    if (p[18] != l->kind || nonce == 0 || nonce == l->nonce)
        return;
    if (l->peer_nonce && l->peer_nonce != nonce)
    {
        // A third kit, or the other one started again. Only change partner while still looking.
        if (l->state != LINK_SEARCHING)
            return;
        l->peer_nonce = 0;
    }
    if (echo && echo != l->nonce)
        return; // already talking to someone else
    if (l->kind == LINK_KIND_PADS && get32(p + 14) != l->game_id)
    {
        l->state = LINK_WRONG_GAME;
        l->last_rx = now(l);
        return;
    }
    if (l->state == LINK_WRONG_GAME)
        l->state = LINK_SEARCHING;

    l->peer_nonce = nonce;
    l->last_rx = now(l);
    if (l->state == LINK_SEARCHING && echo == l->nonce)
    {
        uint32_t mix = l->nonce ^ nonce;
        l->session = (mix ^ mix >> 16) | 1;
        l->player = l->nonce > nonce;
        if (l->player == 1)
            l->delay = p[19] < 1 ? 1 : p[19] > LINK_MAX_DELAY ? LINK_MAX_DELAY : p[19];
        // Nobody has pressed anything during the first frames
        l->local_next = l->remote_next = l->remote_ack = l->delay;
        l->state = LINK_CONNECTED;
        send_hello(l);
    }
    else if (l->state == LINK_SEARCHING || echo == 0)
        send_hello(l); // the other side has not heard us yet
}

static void receive_pads(link_t *l, const uint8_t *p, int len)
{
    uint32_t next = get32(p + 6), ack = get32(p + 10), count = p[22];

    if (len < 23 + (int)count * 2 || count > LINK_HISTORY)
        return;
    for (uint32_t f = next - count; f != next; f++)
    {
        if (f == l->remote_next && f - l->frame < LINK_HISTORY)
        {
            l->pads[1][f % LINK_HISTORY] = get16(p + 23 + (f - (next - count)) * 2);
            l->remote_next++;
        }
    }
    if ((int32_t)(ack - l->remote_ack) > 0 && (int32_t)(l->local_next - ack) >= 0)
        l->remote_ack = ack;
    if ((int32_t)(get32(p + 14) - l->peer_hash_frame) > 0)
    {
        l->peer_hash_frame = get32(p + 14);
        l->peer_hash = get32(p + 18);
    }
}

static void check_hash(link_t *l)
{
    uint32_t f = l->peer_hash_frame; // 1 + the frame it belongs to
    if (f && (int32_t)(l->hash_next - f) >= 0 && l->hash_next - f < LINK_HISTORY
        && l->hashes[(f - 1) % LINK_HISTORY] != l->peer_hash)
        l->desync = true;
}

static void take_offer(link_t *l)
{
    if (l->offer_any && l->offer_seq == l->tx[0].seq && !l->tx_answered)
    {
        l->tx_reply = l->offer_byte;
        l->tx_answered = true;
    }
}

void link_receive(link_t *l, const void *data, int len)
{
    static const uint8_t shortest[] = {[P_HELLO] = 20, [P_PADS] = 23, [P_CABLE] = 10,
        [P_CABLE_REPLY] = 8, [P_CABLE_OFFER] = 10, [P_TEXT] = 7, [P_TEXT_ACK] = 7, [P_BYE] = 6};
    const uint8_t *p = data;

    if (len < HEADER || len > LINK_MAX_PACKET || p[0] != 'R' || p[1] != 'L' || p[2] != LINK_VERSION
        || p[3] < P_HELLO || p[3] > P_BYE || len < shortest[p[3]])
    {
        l->stats.ignored++;
        return;
    }
    if (p[3] == P_HELLO)
    {
        receive_hello(l, p);
        return;
    }
    if (l->state != LINK_CONNECTED || get16(p + 4) != l->session)
    {
        l->stats.ignored++;
        return;
    }
    l->stats.received++;
    l->last_rx = now(l);

    switch (p[3])
    {
    case P_PADS:
        receive_pads(l, p, len);
        check_hash(l);
        break;
    case P_CABLE:
        if (l->rx_any && p[6] == l->rx_seq)
        {
            if (!l->rx_waiting) // our answer was lost
                send_cable_reply(l);
        }
        else if (p[6] == (uint8_t)(l->rx_seq + 1) && !l->rx_waiting)
        {
            l->rx_seq = p[6];
            l->rx_byte = p[7];
            l->rx_due = l->rx_clock + get16(p + 8);
            l->rx_waiting = true;
            l->rx_any = true;
        }
        break;
    case P_CABLE_REPLY:
        for (int i = 0; i < 2; i++)
            if (p[6] == l->tx[i].seq)
                l->tx[i].open = false;
        if (p[6] == l->tx[0].seq && !l->tx_answered)
        {
            l->tx_reply = p[7];
            l->tx_answered = true;
        }
        break;
    case P_CABLE_OFFER:
        if (l->offer_any && (int8_t)(p[8] - l->offer_rev) <= 0)
            break;
        l->offer_seq = p[6];
        l->offer_byte = p[7];
        l->offer_rev = p[8];
        l->offer_any = true;
        for (int i = 0; i < 2; i++) // it can only wait for this one once it has had those before it
            if ((int8_t)(p[6] - l->tx[i].seq) > 0)
                l->tx[i].open = false;
        if (p[6] == (uint8_t)(l->tx[0].seq + 1) && !l->tx_answered)
        {
            l->tx_reply = p[9]; // the answer itself was lost
            l->tx_answered = true;
        }
        take_offer(l);
        break;
    case P_TEXT:
        if (len - 7 > LINK_MAX_TEXT)
            break;
        if (!l->text_any || (int8_t)(p[6] - l->text_seen) > 0) // the rest are late copies
        {
            if (l->text_new)
                break; // the last one has not been read: no receipt, so it is sent again
            memcpy(l->text_in, p + 7, len - 7);
            l->text_in[len - 7] = 0;
            l->text_seen = p[6];
            l->text_any = l->text_new = true;
        }
        uint8_t ack[HEADER + 1] = {[6] = p[6]};
        send_packet(l, P_TEXT_ACK, ack, 1);
        break;
    case P_TEXT_ACK:
        if (p[6] == l->text_id)
            l->text_waiting = false;
        break;
    case P_BYE:
        l->state = LINK_LOST;
        break;
    }
}

link_state_t link_poll(link_t *l)
{
    uint32_t t = now(l);

    if (t - l->last_hello >= HELLO_EVERY && l->state != LINK_LOST)
        send_hello(l); // also shows that we are still here
    if (l->state == LINK_CONNECTED && l->text_waiting && t - l->text_sent >= RESEND_TEXT)
    {
        l->stats.resent++;
        send_text(l);
    }
    if (l->state == LINK_CONNECTED && (l->tx[0].open || l->tx[1].open) && t - l->tx_sent >= RESEND_CABLE)
    {
        l->stats.resent++;
        send_cable(l);
    }
    if (l->state == LINK_CONNECTED && t - l->last_rx >= LOST_AFTER)
        l->state = LINK_LOST;
    return l->state;
}

void link_close(link_t *l)
{
    uint8_t p[HEADER];
    if (l->state == LINK_CONNECTED)
        for (int i = 0; i < 3; i++)
            send_packet(l, P_BYE, p, 0);
    l->state = LINK_LOST;
}

static void count_stall(link_t *l, uint32_t start)
{
    uint32_t took = now(l) - start;
    l->stats.stalls++;
    l->stats.stall_us += took;
    if (took > l->stats.worst_stall_us)
        l->stats.worst_stall_us = took;
}

void link_pads_push(link_t *l, uint16_t pad)
{
    if (l->local_next - l->frame > l->delay)
        return; // already pushed for this frame
    l->pads[0][l->local_next++ % LINK_HISTORY] = pad;
    send_pads(l);
}

bool link_pads_pull(link_t *l, uint16_t out[2], uint32_t timeout_us)
{
    if (l->remote_next == l->frame)
    {
        uint32_t start = now(l), sent = start;
        while (l->remote_next == l->frame)
        {
            uint32_t t = now(l);
            if (t - start >= timeout_us || link_poll(l) != LINK_CONNECTED)
                break;
            if (t - sent >= RESEND_PADS)
            {
                l->stats.resent++;
                send_pads(l);
                sent = t;
            }
            l->io.wait(l->io.ctx, 1000);
        }
        count_stall(l, start);
        if (l->remote_next == l->frame)
            return false;
    }
    int slot = l->frame++ % LINK_HISTORY;
    out[l->player] = l->pads[0][slot];
    out[!l->player] = l->pads[1][slot];
    return true;
}

void link_pads_hash(link_t *l, uint32_t hash)
{
    l->hashes[l->hash_next++ % LINK_HISTORY] = hash;
    check_hash(l);
}

void link_cable_start(link_t *l, uint8_t out, uint32_t clock, uint16_t gap_max)
{
    if (l->state != LINK_CONNECTED)
        return;
    uint32_t gap = clock - l->tx_clock;
    l->tx_clock = clock;
    l->tx[1] = l->tx[0];
    l->tx[0].seq++;
    l->tx[0].byte = out;
    l->tx[0].gap = gap > gap_max ? gap_max : gap;
    l->tx[0].open = true;
    l->tx_answered = false;
    take_offer(l);
    send_cable(l);
}

void link_cable_listen(link_t *l, uint8_t out)
{
    if (l->state != LINK_CONNECTED)
        return;
    // Sent ahead, so that the other side need not wait for an answer. When it gets lost, or the
    // byte is changed too late, the answer to the byte itself still settles it.
    // A byte that is here but not due yet is the one we are waiting for.
    uint8_t seq = l->rx_waiting ? l->rx_seq : l->rx_seq + 1;
    uint8_t p[HEADER + 4] = {[6] = seq, [7] = out, [8] = ++l->listen_rev, [9] = l->rx_reply};
    send_packet(l, P_CABLE_OFFER, p, 4);
}

int link_cable_finish(link_t *l, uint32_t timeout_us)
{
    if (l->state != LINK_CONNECTED)
        return -1;
    if (!l->tx_answered)
    {
        uint32_t start = now(l);
        while (!l->tx_answered)
        {
            if (now(l) - start >= timeout_us)
                l->state = LINK_LOST; // as good as unplugged; the count of bytes no longer agrees
            if (link_poll(l) != LINK_CONNECTED)
                break;
            // Both kits clocking at once: the other one waits for us just as we wait for it
            if (l->rx_waiting)
                link_cable_reply(l, l->rx_due, 0);
            l->io.wait(l->io.ctx, 1000);
        }
        count_stall(l, start);
        if (!l->tx_answered)
            return -1;
    }
    return l->tx_reply;
}

bool link_cable_incoming(link_t *l, uint32_t clock, uint8_t *in)
{
    // Our own Game Boy must have run at least as long as the other one did since the last byte,
    // or its program has not had the time to prepare the next one.
    if (!l->rx_waiting || (int32_t)(clock - l->rx_due) < 0)
        return false;
    *in = l->rx_byte;
    return true;
}

void link_cable_reply(link_t *l, uint32_t clock, uint8_t out)
{
    l->rx_reply = out;
    l->rx_clock = clock;
    l->rx_waiting = false;
    send_cable_reply(l);
}

bool link_text_send(link_t *l, const char *text)
{
    size_t len = strlen(text);
    if (l->state != LINK_CONNECTED || l->text_waiting || len > LINK_MAX_TEXT)
        return false;
    memcpy(l->text_out, text, len);
    l->text_len = len;
    l->text_id++;
    l->text_waiting = true;
    send_text(l);
    return true;
}

const char *link_text_get(link_t *l)
{
    if (!l->text_new)
        return NULL;
    l->text_new = false;
    return l->text_in;
}
