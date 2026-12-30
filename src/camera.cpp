#include "camera.h"

#include <cassert>

#include <libcamera/control_ids.h>
#include <libcamera/controls.h>
#include <libcamera/formats.h>
#include <sys/mman.h>
#include <unistd.h>

namespace
{
void
setRequestControls(libcamera::Request& request)
{
    std::int64_t const value_pair[2]{ 10000, 10000 };
    request.controls().set(libcamera::controls::FrameDurationLimits,
                           libcamera::Span<std::int64_t const, 2>(value_pair));
    request.controls().set(libcamera::controls::AeEnable, false);
    request.controls().set(libcamera::controls::ExposureTime,
                           static_cast<std::int32_t>(5000));
    request.controls().set(libcamera::controls::AnalogueGain, 6.0f);
}
}

Camera::Camera(PutFrameFuncT put_frame_function)
  : camera_manager_{ std::make_unique<libcamera::CameraManager>() }
  , put_frame_function_{ put_frame_function }
  , is_running_{ false }
{
    camera_manager_->start();
    std::string const camera_id{ camera_manager_->cameras()[0U]->id() };
    std::cout << "Using camera '" << camera_id << "'.\n";
    camera_ = camera_manager_->get(camera_id);

    // Configure camera.
    config_ =
      camera_->generateConfiguration({ libcamera::StreamRole::VideoRecording });

    libcamera::StreamConfiguration& stream_config{ config_->at(0) };
    stream_config.size.width  = 640;
    stream_config.size.height = 480;
    stream_config.pixelFormat = libcamera::formats::YUYV;
    config_->validate();

    for (libcamera::PixelFormat const& fmt :
         stream_config.formats().pixelformats())
    {
        std::cout << "Supported format: " << fmt.toString() << std::endl;
    }
    std::cout << "Using configuration: " << stream_config.toString()
              << std::endl;

    camera_->acquire();
    camera_->configure(config_.get());

    // Allocate frame buffers.
    libcamera::Stream* const stream{ stream_config.stream() };
    frame_buffer_allocator_ =
      std::make_unique<libcamera::FrameBufferAllocator>(camera_);
    std::int32_t const ret{ frame_buffer_allocator_->allocate(stream) };
    assert(ret >= 0); // TOOD: Check if asserts are kept in opt builds.

    // Create requests.
    std::vector<std::unique_ptr<libcamera::FrameBuffer>> const& buffers{
        frame_buffer_allocator_->buffers(stream)
    };
    for (std::unique_ptr<libcamera::FrameBuffer> const& buffer : buffers)
    {
        std::unique_ptr<libcamera::Request> request{ camera_->createRequest() };
        assert(request);

        std::int32_t const ret{ request->addBuffer(stream, buffer.get()) };
        assert(ret == 0);

        setRequestControls(*request);
        requests_.push_back(std::move(request));

        mapPlanePixels(*buffer);
    }

    camera_->requestCompleted.connect(this, &Camera::request_completed);
}

Camera::~Camera()
{
    stop();
    frame_buffer_allocator_->free(config_->at(0).stream());
    frame_buffer_allocator_.reset();
    camera_->release();
    camera_.reset();
    camera_manager_->stop();
    unmapPlanePixels();
}

void
Camera::start()
{
    camera_->start();
    for (std::unique_ptr<libcamera::Request>& request : requests_)
        camera_->queueRequest(request.get());
    is_running_ = true;
}

void
Camera::stop()
{
    is_running_ = false;
    camera_->stop();
}

void
Camera::request_completed(libcamera::Request* request)
{
    if (request->status() == libcamera::Request::RequestComplete)
    {
        libcamera::Request::BufferMap const& buffers{ request->buffers() };
        assert(buffers.size() == 1U);

        libcamera::FrameBuffer::Plane const& plane{
            buffers.cbegin()->second->planes().front()
        };
        auto const pixels_it = plane_pixels_.find(&plane);
        assert(pixels_it != plane_pixels_.end());

        libcamera::Camera& camera{ *camera_ };
        bool& is_running{ is_running_ };
        // This is a little bit weird. The unique_ptr doesn't own the data, it's
        // just used for non-copyability and to queue the request on destruction
        // (i.e. after Pixels is used). A better solution would be to create
        // some custom class that doesn't own the date.
        // TODO: Comment above.
        CustomDestructionPixels pixels{
            &pixels_it->second,
            [&camera, request, &is_running](Pixels*) mutable {
                if (is_running)
                {
                    setRequestControls(*request);
                    request->reuse(libcamera::Request::ReuseBuffers);
                    camera.queueRequest(request);
                }
            }
        };
        put_frame_function_(std::move(pixels));
    }
}

void
Camera::mapPlanePixels(libcamera::FrameBuffer const& buffer)
{
    for (libcamera::FrameBuffer::Plane const& plane : buffer.planes())
    {
        void* memory{ mmap(nullptr,
                           plane.length,
                           PROT_READ,
                           MAP_SHARED,
                           plane.fd.get(),
                           0) };
        assert(memory != MAP_FAILED);
        std::uint8_t* const pixels{ static_cast<std::uint8_t*>(memory) };
        plane_pixels_[&plane] = Pixels{ pixels, plane.length };
    }
}

void
Camera::unmapPlanePixels()
{
    for (auto const& plane_and_pixels : plane_pixels_)
    {
        Pixels const& pixels{ plane_and_pixels.second };
        munmap(static_cast<void*>(pixels.pixels), pixels.length);
    }
}
