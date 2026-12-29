#include "camera.h"
#include "pixels.h"

#include <thread>

using namespace std::chrono_literals;

std::int32_t
main()
{
    // ColorDiffFindingPipeline pipeline{};
    // FrameProcessingQueue frame_queue{pipeline.getProcessCallback()};
    auto callback = [](CustomDestructionPixels) {
        // TODO: pass the pixels to the grabber.
    };
    Camera camera{ callback };
    camera.start();
    std::this_thread::sleep_for(1000ms);
    camera.stop();
}
