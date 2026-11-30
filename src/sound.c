#include "sound.h"
#include "orig.h"
#include "rsrc.h"
#include "util.h"

#include <SDL.h>
#include <string.h>

#define NUM_CHANNELS 8

typedef struct {
    int16_t *pcm;      /* mono, signed 16-bit */
    int      frames;
    int      rate;
    int      priority, loops, max_simul;
} Sample;

typedef struct {
    int      snd;      /* -1 = free */
    double   pos;      /* in source frames */
    double   step;
    uint32_t started;
} Channel;

static Sample            s_samples[SND_COUNT];
static Channel           s_ch[NUM_CHANNELS];
static SDL_AudioDeviceID s_dev;
static int               s_rate = 44100;
static int               s_enabled = 1;

/* Decodes a format-1 'snd ' resource holding one bufferCmd/soundCmd. */
static int decode_snd(const uint8_t *d, uint32_t size, Sample *out)
{
    if (size < 20 || be16(d) != 1) return 0;
    int nmods = be16(d + 2);
    const uint8_t *p = d + 4 + 6 * nmods;
    int ncmds = be16(p);
    p += 2;
    uint32_t hdr = 0;
    for (int i = 0; i < ncmds; i++, p += 8) {
        uint16_t cmd = be16(p) & 0x7fff;
        if (cmd == 0x51 || cmd == 0x50) hdr = be32(p + 4); /* bufferCmd / soundCmd */
    }
    if (!hdr || hdr + 22 > size) return 0;
    const uint8_t *h = d + hdr;
    uint32_t rate_fixed = be32(h + 8);
    uint8_t  encode = h[20];
    out->rate = (int)(rate_fixed >> 16);
    if (out->rate <= 0) out->rate = 22050;

    if (encode == 0x00) {               /* standard header: 8-bit offset-binary */
        uint32_t n = be32(h + 4);
        if (hdr + 22 + n > size) n = size - hdr - 22;
        out->frames = (int)n;
        out->pcm = (int16_t *)malloc(sizeof(int16_t) * n);
        for (uint32_t i = 0; i < n; i++) out->pcm[i] = (int16_t)((h[22 + i] - 128) << 8);
        return 1;
    }
    if (encode == 0xff) {               /* extended header */
        int      chans  = (int)be32(h + 4);
        uint32_t frames = be32(h + 22);
        int      bits   = be16(h + 48);
        const uint8_t *s = h + 64;
        int bps = bits / 8;
        uint32_t avail = (size - (hdr + 64)) / (uint32_t)(bps * chans);
        if (frames > avail) frames = avail;
        out->frames = (int)frames;
        out->pcm = (int16_t *)malloc(sizeof(int16_t) * frames);
        for (uint32_t i = 0; i < frames; i++) {
            int acc = 0;
            for (int c = 0; c < chans; c++) {
                const uint8_t *q = s + ((size_t)i * chans + c) * bps;
                acc += bits == 16 ? (int16_t)be16(q) : ((q[0] - 128) << 8);
            }
            out->pcm[i] = (int16_t)(acc / chans);
        }
        return 1;
    }
    LOG("snd: unsupported encoding 0x%02x", encode);
    return 0;
}

static void SDLCALL mix(void *ud, Uint8 *stream, int len)
{
    int16_t *outp = (int16_t *)stream;
    int frames = len / 4; /* stereo s16 */
    memset(stream, 0, (size_t)len);
    for (int c = 0; c < NUM_CHANNELS; c++) {
        Channel *ch = &s_ch[c];
        if (ch->snd < 0) continue;
        Sample *sm = &s_samples[ch->snd];
        for (int i = 0; i < frames; i++) {
            int idx = (int)ch->pos;
            if (idx >= sm->frames) {
                if (sm->loops) { ch->pos = 0; idx = 0; }
                else { ch->snd = -1; break; }
            }
            int v = sm->pcm[idx] / 2;
            int l = outp[2 * i] + v, r = outp[2 * i + 1] + v;
            outp[2 * i]     = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            outp[2 * i + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
            ch->pos += ch->step;
        }
    }
}

void sound_init(void)
{
    for (int i = 0; i < SND_COUNT; i++) {
        Sample *sm = &s_samples[i];
        sm->priority  = (int8_t)orig_u8(0x5a358 + 3 * i);
        sm->loops     = orig_u8(0x5a359 + 3 * i);
        sm->max_simul = (int8_t)orig_u8(0x5a35a + 3 * i);
        const Resource *r = rsrc_get("snd ", 16200 + i);
        if (!r || !decode_snd(r->data, r->size, sm)) LOG("sound %d missing", i);
    }
    for (int c = 0; c < NUM_CHANNELS; c++) s_ch[c].snd = -1;

    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof want);
    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = mix;
    s_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!s_dev) { LOG("audio: %s", SDL_GetError()); return; }
    s_rate = have.freq;
    SDL_PauseAudioDevice(s_dev, 0);
}

void sound_shutdown(void)
{
    if (s_dev) SDL_CloseAudioDevice(s_dev);
    s_dev = 0;
}

void sound_set_enabled(int on) { s_enabled = on; }

/* Channel choice mirrors FUN_0003cd1c: honour max-simultaneous, then use a
 * free channel, else steal one playing a lower-priority sound. */
void sound_play(int idx)
{
    if (!s_dev || !s_enabled || idx < 0 || idx >= SND_COUNT || !s_samples[idx].pcm) return;
    Sample *sm = &s_samples[idx];
    SDL_LockAudioDevice(s_dev);
    uint32_t now = SDL_GetTicks();
    int same = 0, slot = -1;
    for (int c = 0; c < NUM_CHANNELS; c++)
        if (s_ch[c].snd == idx && now - s_ch[c].started <= 2000 / 60 + 1) same++;
    if (same >= sm->max_simul && sm->max_simul > 0) goto done;
    for (int c = 0; c < NUM_CHANNELS && slot < 0; c++)
        if (s_ch[c].snd < 0) slot = c;
    for (int c = 0; c < NUM_CHANNELS && slot < 0; c++)
        if (s_samples[s_ch[c].snd].priority < sm->priority) slot = c;
    if (slot >= 0) {
        s_ch[slot].snd = idx;
        s_ch[slot].pos = 0;
        s_ch[slot].step = (double)sm->rate / s_rate;
        s_ch[slot].started = now;
    }
done:
    SDL_UnlockAudioDevice(s_dev);
}

void sound_stop(int idx)
{
    if (!s_dev) return;
    SDL_LockAudioDevice(s_dev);
    for (int c = 0; c < NUM_CHANNELS; c++)
        if (s_ch[c].snd == idx) s_ch[c].snd = -1;
    SDL_UnlockAudioDevice(s_dev);
}

int sound_is_playing(int idx)
{
    int r = 0;
    if (!s_dev) return 0;
    SDL_LockAudioDevice(s_dev);
    for (int c = 0; c < NUM_CHANNELS; c++)
        if (s_ch[c].snd == idx) r = 1;
    SDL_UnlockAudioDevice(s_dev);
    return r;
}
