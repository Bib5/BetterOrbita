// Quiet music for the home screen. It is made here, note by note: Sony's own piece is not ours to give away.
// Slow chords that melt into each other, now and then a soft bell, and an echo. A file of the user's own,
// /data/orbita/music.wav (48 kHz, 16 bit, stereo), takes its place.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <vector>

namespace music {
const int RATE = 48000, TABLE = 4096;
static std::atomic<bool> wanted{true}; // the user's choice
static std::atomic<bool> quiet{false}; // a call, or a game is about to start: it steps back
static std::atomic<const std::vector<int16_t> *> own{nullptr};

struct Tone { uint32_t at, step; };
struct Player {
    float sine[TABLE + 1];
    struct Pad { Tone tone[4][3]; float level = 0; bool up = false; } pad[2]; // two chords: one comes, one goes
    struct Bell { Tone tone; float level = 0, side = 0.5f; } bell[4];
    std::vector<float> echo[2];
    size_t head[2] = {0, 0}, ownAt = 0;
    int chord = -1, turn = 0, untilChord = 0, untilBell = RATE * 6, nextBell = 0;
    uint32_t dice = 0x2545f491;
    float gain = 0, warm[2] = {0, 0};
    Player() {
        for (int i = 0; i <= TABLE; i++) sine[i] = sinf(i * 6.2831853f / TABLE);
        echo[0].assign(RATE * 43 / 100, 0.f), echo[1].assign(RATE * 59 / 100, 0.f);
    }
    float wave(Tone &t) {
        const float v = sine[t.at >> 20];
        t.at += t.step;
        return v;
    }
    static Tone note(float semitones, float cents = 0) { // from A2
        return {0, (uint32_t)(110.f * powf(2.f, (semitones + cents / 100.f) / 12.f) / RATE * 4294967296.f)};
    }
    uint32_t roll(uint32_t n) { return dice ^= dice << 13, dice ^= dice >> 17, dice ^= dice << 5, dice % n; }
    // adds n stereo frames to mix; about -20 dB at the loudest
    void add(int *mix, int n) {
        // Dmaj9, Bm9, Gmaj9, Em9, F#m7, Gmaj9, A13sus, Dmaj9 (semitones above A2)
        static const int chords[8][4] = {{5, 12, 16, 21}, {2, 9, 16, 21}, {-2, 9, 14, 21}, {-5, 10, 14, 19}, {-3, 7, 12, 16}, {-2, 7, 14, 17}, {0, 7, 14, 17}, {5, 9, 16, 19}};
        static const int scale[8] = {29, 31, 33, 36, 38, 41, 43, 45};
        const float target = wanted && !quiet ? 1.f : 0.f;
        if (target == 0 && gain < 0.0005f) { gain = 0; return; }
        const std::vector<int16_t> *mine = own;
        for (int i = 0; i < n; i++) {
            gain += (target - gain) * (target > gain ? 0.00002f : 0.00012f); // about two seconds in, a third of one out
            if (mine && mine->size() > 1) {
                if (ownAt + 1 >= mine->size()) ownAt = 0;
                mix[i * 2] += (int)((*mine)[ownAt] * gain * 0.6f), mix[i * 2 + 1] += (int)((*mine)[ownAt + 1] * gain * 0.6f), ownAt += 2;
                continue;
            }
            if (--untilChord <= 0) {
                untilChord = RATE * 9, chord = (chord + 1) % 8, turn ^= 1;
                for (int v = 0; v < 4; v++)
                    for (int k = 0; k < 3; k++) {
                        pad[turn].tone[v][k] = note((float)chords[chord][v] + (k == 2 ? 12.f : 0.f), k == 0 ? -4.f : k == 1 ? 4.f : 0.f);
                        pad[turn].tone[v][k].at = roll(0xffffffffu);
                    }
                pad[turn].up = true, pad[turn ^ 1].up = false;
            }
            if (--untilBell <= 0) {
                untilBell = RATE * 2 + (int)roll(RATE * 5);
                Bell &b = bell[nextBell++ & 3];
                b.tone = note((float)scale[roll(8)]), b.level = 0.10f + roll(100) * 0.0006f, b.side = 0.2f + roll(100) * 0.006f;
            }
            float l = 0, r = 0;
            for (Pad &p : pad) {
                p.level += ((p.up ? 1.f : 0.f) - p.level) * (p.up ? 0.0000075f : 0.0000055f);
                if (p.level < 0.0005f) continue;
                for (int v = 0; v < 4; v++) {
                    const float a = wave(p.tone[v][0]), b = wave(p.tone[v][1]), c = wave(p.tone[v][2]) * 0.18f, k = p.level * (v == 0 ? 0.20f : 0.13f);
                    l += (a + b * 0.45f + c) * k, r += (b + a * 0.45f + c) * k;
                }
            }
            for (Bell &b : bell) {
                if (b.level < 0.0004f) continue;
                const float s = wave(b.tone) * b.level;
                b.level *= 0.99997f;
                l += s * (1 - b.side), r += s * b.side;
            }
            float &el = echo[0][head[0]], &er = echo[1][head[1]];
            const float wl = l + er * 0.42f, wr = r + el * 0.42f; // the echo crosses from side to side
            warm[0] += (wl - warm[0]) * 0.25f, warm[1] += (wr - warm[1]) * 0.25f; // and loses its edge on the way
            el = warm[0], er = warm[1];
            if (++head[0] >= echo[0].size()) head[0] = 0;
            if (++head[1] >= echo[1].size()) head[1] = 0;
            mix[i * 2] += (int)((l * 0.7f + el * 0.5f) * gain * 2600.f), mix[i * 2 + 1] += (int)((r * 0.7f + er * 0.5f) * gain * 2600.f);
        }
    }
};
// false: there is no such file, or it is of another kind
static bool loadOwn(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char h[12], c[8];
    bool ok = fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4), right = false;
    std::vector<int16_t> *out = new std::vector<int16_t>();
    while (ok && fread(c, 1, 8, f) == 8) {
        const uint32_t size = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
        if (!memcmp(c, "fmt ", 4) && size >= 16 && size < 256) {
            unsigned char m[256];
            ok = fread(m, 1, size, f) == size;
            right = ok && (m[0] == 1 || m[0] == 0xfe) && m[2] == 2 && (m[4] | m[5] << 8 | m[6] << 16) == RATE && m[14] == 16;
        } else if (!memcmp(c, "data", 4)) {
            const size_t most = 48u << 20, take = size < most ? size : most; // about four minutes
            if (right) out->resize(take / 4 * 2), out->resize(fread(out->data(), 4, take / 4, f) * 2);
            break;
        } else if (fseek(f, size + (size & 1), SEEK_CUR)) break;
    }
    fclose(f);
    if (out->size() < (size_t)RATE) return delete out, false;
    own = out;
    return true;
}
}
