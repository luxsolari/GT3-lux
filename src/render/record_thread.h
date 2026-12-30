#pragma once

// One command buffer recorded on a worker thread while the caller records another, then submitted when the caller says,
// so that the GPU gets the two in the order it would have from one thread. SDL wants a command buffer used and
// submitted on the thread that acquired it: the worker does both.

#include "base/log.h"

#include <SDL3/SDL_gpu.h>

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace gt3r::render {

class RecordThread {
public:
    RecordThread() = default;
    RecordThread(const RecordThread&) = delete;
    RecordThread& operator=(const RecordThread&) = delete;
    ~RecordThread() {
        if (!thread_.joinable()) return;
        submit();
        {
            std::lock_guard lock(mutex_);
            state_ = State::Quit;
        }
        changed_.notify_all();
        thread_.join();
    }

    // Starts `record` on the worker, into a command buffer of its own. What it reads must not change until submit().
    void start(SDL_GPUDevice* dev, std::function<void(SDL_GPUCommandBuffer*)> record) {
        submit(); // (one at a time)
        {
            std::lock_guard lock(mutex_);
            dev_ = dev, record_ = std::move(record), state_ = State::Record;
        }
        if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
        changed_.notify_all();
    }

    // Waits for the recording and submits it; nothing when none was started. False when the worker got no command
    // buffer (nothing was recorded).
    bool submit() {
        std::unique_lock lock(mutex_);
        if (state_ == State::Idle) return ok_;
        changed_.wait(lock, [this] { return state_ == State::Recorded; });
        state_ = State::Submit;
        changed_.notify_all();
        changed_.wait(lock, [this] { return state_ == State::Idle; });
        return ok_;
    }

private:
    enum class State { Idle, Record, Recorded, Submit, Quit };

    void run() {
        std::unique_lock lock(mutex_);
        for (;;) {
            changed_.wait(lock, [this] { return state_ == State::Record || state_ == State::Quit; });
            if (state_ == State::Quit) return;
            lock.unlock();
            SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev_);
            if (cmd) record_(cmd);
            else LOG_WARN("Record thread: no command buffer: %s", SDL_GetError());
            lock.lock();
            ok_ = cmd != nullptr;
            state_ = State::Recorded;
            changed_.notify_all();
            changed_.wait(lock, [this] { return state_ == State::Submit; });
            lock.unlock();
            if (cmd && !SDL_SubmitGPUCommandBuffer(cmd)) LOG_WARN("Record thread: submit failed: %s", SDL_GetError());
            lock.lock();
            state_ = State::Idle;
            changed_.notify_all();
        }
    }

    std::mutex mutex_;
    std::condition_variable changed_;
    std::thread thread_;
    std::function<void(SDL_GPUCommandBuffer*)> record_;
    SDL_GPUDevice* dev_ = nullptr;
    State state_ = State::Idle;
    bool ok_ = true;
};

} // namespace gt3r::render
