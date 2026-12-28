#ifndef CAMERA_H
#define CAMERA_H

#include <memory>
#include <unordered_map>
#include <vector>

#include <libcamera/camera.h>
#include <libcamera/camera_manager.h>
#include <libcamera/framebuffer_allocator.h>

struct Pixels
{
    std::uint8_t* pixels;
    std::uint32_t length;
};

class Camera
{
  public:
    using PutFrameFuncT = std::function<void()> const;

    Camera(PutFrameFuncT process_frame_function);
    ~Camera();

    void start();
    void stop();

  private:
    void request_completed(libcamera::Request* request);
    void mapPlanePixels(libcamera::FrameBuffer const& buffer);
    void unmapPlanePixels();

    std::unique_ptr<libcamera::CameraManager> camera_manager_;
    std::shared_ptr<libcamera::Camera> camera_;
    std::unique_ptr<libcamera::CameraConfiguration> config_;
    std::unique_ptr<libcamera::FrameBufferAllocator> frame_buffer_allocator_;
    std::vector<std::unique_ptr<libcamera::Request>> requests_;
    std::unordered_map<libcamera::FrameBuffer::Plane const*, Pixels>
      plane_pixels_;
    PutFrameFuncT put_frame_function_;
};

#endif
