#ifndef CAMERA_H
#define CAMERA_H

#include <memory>
#include <vector>

#include <libcamera/camera.h>
#include <libcamera/camera_manager.h>
#include <libcamera/framebuffer_allocator.h>

class Image
{};

class Camera
{
  public:
    using ProcessFrameFuncT = std::function<void(Image const&)> const;

    Camera(ProcessFrameFuncT process_frame_function);
    ~Camera();

    void start();
    void stop();
    void request_completed(libcamera::Request* request);
  private:
    std::unique_ptr<libcamera::CameraManager> camera_manager_;
    std::shared_ptr<libcamera::Camera> camera_;
    std::unique_ptr<libcamera::CameraConfiguration> config_;
    std::unique_ptr<libcamera::FrameBufferAllocator> frame_buffer_allocator_;
    std::vector<std::unique_ptr<libcamera::Request>> requests_;
    ProcessFrameFuncT process_frame_function_;
};

#endif
