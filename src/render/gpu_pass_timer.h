#pragma once

#include "base/log.h"

#include <SDL3/SDL.h>

#include <cstdlib>
#include <map>
#include <string>

namespace gt3r::render {

// GT3R_GPU_PASS_TIMING=<warm-up frames>: the GPU time of each pass, for finding what a picture costs.
// SDL_GPU has no timestamp queries, so each mark submits what was recorded since the last one and waits
// for it. The frame is serialized and slower, and each figure holds one submission's latency (the "empty"
// line measures it): compare passes with each other, and take whole-frame costs from a normal run.
class GpuPassTimer {
public:
    // Ends the pass `label`: `cmd` is submitted and waited for, and replaced by a new command buffer.
    void mark(SDL_GPUDevice* dev, SDL_GPUCommandBuffer*& cmd, const char* label, uint64_t frame) {
        if (warmup_ < 0 || !cmd) return;
        SDL_WaitForGPUIdle(dev); // (work submitted elsewhere is not this pass's)
        const Uint64 t0 = SDL_GetTicksNS();
        SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
        if (fence) {
            SDL_WaitForGPUFences(dev, true, &fence, 1);
            SDL_ReleaseGPUFence(dev, fence);
        }
        const double ms = double(SDL_GetTicksNS() - t0) / 1e6;
        cmd = SDL_AcquireGPUCommandBuffer(dev);
        if (!seen_first_) first_ = frame, seen_first_ = true;
        if (frame < first_ + uint64_t(warmup_)) return;
        if (frame != last_) last_ = frame, ++frames_;
        total_[label] += ms;
    }

    // The mean of each pass per frame, in the log.
    void report() {
        if (!frames_) return;
        double sum = 0;
        for (const auto& [label, ms] : total_) {
            LOG_INFO("GPU pass: %-14s %7.3f ms/frame", label.c_str(), ms / frames_);
            sum += ms;
        }
        LOG_INFO("GPU pass: %-14s %7.3f ms/frame over %d frames", "all", sum / frames_, frames_);
        total_.clear(), frames_ = 0;
    }

private:
    static int env_warmup() {
        const char* e = SDL_getenv("GT3R_GPU_PASS_TIMING");
        return e && *e ? std::atoi(e) : -1;
    }
    const int warmup_ = env_warmup();
    std::map<std::string, double> total_;
    uint64_t first_ = 0, last_ = ~0ull;
    bool seen_first_ = false;
    int frames_ = 0;
};

inline GpuPassTimer& gpu_pass_timer() {
    static GpuPassTimer timer;
    return timer;
}

} // namespace gt3r::render
