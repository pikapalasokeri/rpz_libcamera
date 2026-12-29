#ifndef PIXELS_H
#define PIXELS_H

#include <cstdint>
#include <functional>
#include <memory>

struct Pixels
{
    std::uint8_t* pixels;
    std::uint32_t length;
};

using CustomDestructionPixels =
  std::unique_ptr<Pixels, std::function<void(Pixels*)>>;

#endif
