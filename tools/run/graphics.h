// OpenOrbis' Scene2D over the simulated screen (run.cpp).
#pragma once
#include <orbis/VideoOut.h>
struct Color { uint8_t r, g, b; };
class Scene2D {
  public:
    int video = -1, activeFrameBufferIdx = 0;
    char *frameBuffers[2];
    Scene2D(int, int, int) {}
    bool Init(size_t, int) {
        video = sceVideoOutOpen(255, 0, 0, 0);
        for (auto &p : frameBuffers) p = (char *)calloc(1920 * 1080, 4);
        return sceVideoOutRegisterBuffers(video, 0, (void **)frameBuffers, 2, 0) >= 0;
    }
    bool InitFont(FT_Face *f, const char *path, int);
    void SubmitFlip(int n) { sceVideoOutSubmitFlip(video, activeFrameBufferIdx, 1, n); }
    void FrameWait(int) { while (sceVideoOutIsFlipPending(video) > 0) usleep(300); }
    void FrameBufferSwap() { activeFrameBufferIdx ^= 1; }
};
