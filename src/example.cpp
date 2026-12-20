#include <iomanip>
#include <iostream>
#include <memory>
#include <thread>

#include <libcamera/camera.h>
#include <libcamera/camera_manager.h>
#include <libcamera/control_ids.h>
#include <libcamera/controls.h>
#include <libcamera/framebuffer.h>
#include <libcamera/framebuffer_allocator.h>

using namespace libcamera;
using namespace std::chrono_literals;

static std::shared_ptr<Camera> camera;
static std::int32_t n_frames{ 0 };

void
setRequestControls(Request& request)
{
    std::int64_t const value_pair[2]{ 10000, 10000 };
    request.controls().set(libcamera::controls::FrameDurationLimits,
                           libcamera::Span<const std::int64_t, 2>(value_pair));
    request.controls().set(controls::AeEnable, false);
    request.controls().set(controls::ExposureTime,
                           static_cast<std::int32_t>(5000));
    request.controls().set(controls::AnalogueGain, 6.0f);
}

static void
requestComplete(Request* request)
{
    if (request->status() == Request::RequestComplete)
    {
        std::map<Stream const*, FrameBuffer*> const& buffers{
            request->buffers()
        };
        assert(buffers.size() == 1U);

        ++n_frames;

        // for (auto bufferPair : buffers)
        //{
        //     FrameBuffer* buffer{ bufferPair.second };
        //     FrameMetadata const& metadata{ buffer->metadata() };
        //
        //     std::cout << " seq: " << std::setw(6) << std::setfill('0')
        //               << metadata.sequence << " bytesused: ";
        //
        //     std::uint32_t nplane{ 0U };
        //     for (FrameMetadata::Plane const& plane : metadata.planes())
        //     {
        //         std::cout << plane.bytesused;
        //         if (++nplane < metadata.planes().size())
        //             std::cout << "/";
        //     }
        //
        //     std::cout << "\n";
        // }

        setRequestControls(*request);

        request->reuse(Request::ReuseBuffers);
        camera->queueRequest(request);
    }
}

int
main()
{
    std::unique_ptr<CameraManager> cm{ std::make_unique<CameraManager>() };
    cm->start();

    for (const auto& camera : cm->cameras())
        std::cout << "camera->id(): " << camera->id() << std::endl;

    std::string const cameraId{ cm->cameras()[0U]->id() };

    camera = cm->get(cameraId);

    std::unique_ptr<CameraConfiguration> const config{
        camera->generateConfiguration({ StreamRole::VideoRecording })
    };

    StreamConfiguration& streamConfig{ config->at(0) };
    std::cout << "Default configuration is: " << streamConfig.toString()
              << std::endl;

    streamConfig.size.width  = 640;
    streamConfig.size.height = 480;
    config->validate();
    std::cout << "Updated configuration is: " << streamConfig.toString()
              << std::endl;

    camera->acquire();
    camera->configure(config.get());

    auto allocator = std::make_unique<FrameBufferAllocator>(camera);

    for (StreamConfiguration& cfg : *config)
    {
        std::int32_t const ret{ allocator->allocate(cfg.stream()) };
        if (ret < 0)
        {
            std::cerr << "Can't allocate buffers" << std::endl;
            return -ENOMEM;
        }

        std::size_t const allocated{ allocator->buffers(cfg.stream()).size() };
        std::cout << "Allocated " << allocated << " buffers for stream"
                  << std::endl;
    }

    Stream* const stream{ streamConfig.stream() };
    std::vector<std::unique_ptr<FrameBuffer>> const& buffers{
        allocator->buffers(stream)
    };
    std::vector<std::unique_ptr<Request>> requests;
    for (std::unique_ptr<FrameBuffer> const& buffer : buffers)
    {
        std::unique_ptr<Request> request{ camera->createRequest() };
        if (!request)
        {
            std::cerr << "Can't create request" << std::endl;
            return -ENOMEM;
        }

        std::int32_t const ret{ request->addBuffer(stream, buffer.get()) };
        if (ret < 0)
        {
            std::cerr << "Can't set buffer for request" << std::endl;
            return ret;
        }

        setRequestControls(*request);

        requests.push_back(std::move(request));
    }

    camera->requestCompleted.connect(requestComplete);
    camera->start();
    for (std::unique_ptr<Request>& request : requests)
        camera->queueRequest(request.get());
    std::this_thread::sleep_for(5000ms);

    camera->stop();
    allocator->free(stream);
    allocator.reset();
    camera->release();
    camera.reset();
    cm->stop();

    std::cout << "num frames grabbed: " << n_frames
              << "   fps: " << (n_frames / 5) << std::endl;
    return 0;
}
