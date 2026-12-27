#include "camera.h"

#include <cassert>

#include <libcamera/control_ids.h>
#include <libcamera/controls.h>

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

Camera::Camera(ProcessFrameFuncT process_frame_function)
  : camera_manager_{ std::make_unique<libcamera::CameraManager>() }
  , process_frame_function_{ process_frame_function }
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
    config_->validate();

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
}

void
Camera::start()
{
    camera_->start();
    for (std::unique_ptr<libcamera::Request>& request : requests_)
        camera_->queueRequest(request.get());
}

void
Camera::stop()
{
    camera_->stop();
}

void
Camera::request_completed(libcamera::Request* request)
{
    if (request->status() == libcamera::Request::RequestComplete)
    {
        std::map<libcamera::Stream const*, libcamera::FrameBuffer*> const&
          buffers{ request->buffers() };
        assert(buffers.size() == 1U);

        Image img{};
        // TODO: Copy pixels into img.
        process_frame_function_(img);

        setRequestControls(*request);
        request->reuse(libcamera::Request::ReuseBuffers);
        camera_->queueRequest(request);
    }
}
