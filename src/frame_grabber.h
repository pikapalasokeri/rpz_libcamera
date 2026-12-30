#ifndef FRAME_GRABBER_H
#define FRAME_GRABBER_H

#include "pixels.h"

#include <condition_variable>
#include <functional>
#include <mutex>

class FrameGrabber
{
  public:
    FrameGrabber() = default;

    CustomDestructionPixels get()
    {
        std::unique_lock lock{ mutex_ };
        if (!ready_)
        {
            cv_.wait_for(lock,
                         std::chrono::milliseconds(500),
                         [&ready = this->ready_] { return ready; });
        }

        ready_ = false;
        CustomDestructionPixels ret{ std::move(data_) };
        lock.unlock();
        return ret;
    }

    void put(CustomDestructionPixels pixels)
    {
        {
            std::lock_guard lock{ mutex_ };
            data_  = std::move(pixels);
            ready_ = true;
        }
        cv_.notify_one();
    }

  private:
    std::mutex mutex_;
    std::condition_variable cv_;
    bool ready_ = false;

    CustomDestructionPixels data_;
};

#endif
