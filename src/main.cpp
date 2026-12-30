#include "camera.h"
#include "frame_grabber.h"
#include "pixels.h"

#include <thread>

using namespace std::chrono_literals;

std::int32_t
main()
{
    FrameGrabber frame_grabber{};
    auto grab_callback = [&frame_grabber](CustomDestructionPixels pixels) {
        frame_grabber.put(std::move(pixels));
    };
    Camera camera{ grab_callback };
    camera.start();

    for (std::int32_t i{ 0 }; i < 30; ++i)
    {
        CustomDestructionPixels pixels{ frame_grabber.get() };
        std::cout << "grabbed size " << pixels->length << std::endl;
        // Do processing here.
    }

    camera.stop();
}
