#include "camera.h"

std::int32_t
main()
{
    // ColorDiffFindingPipeline pipeline{};
    // FrameProcessingQueue frame_queue{pipeline.getProcessCallback()};
    auto callback = [](Image const&){};
    Camera camera{callback};
    camera.start();
    camera.stop();
}
