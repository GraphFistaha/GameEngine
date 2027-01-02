//=========================================
/// \file    PixelFormat.hpp
/// \brief   Decoded pixel channel layouts.
//=========================================
#pragma once

#include <cstdint>

namespace GameFramework
{
/// Describes consecutive unsigned 8-bit channels in each pixel.
enum class PixelFormat : uint8_t
{
  Gray8,
  GrayAlpha8,
  RGB8,
  RGBA8
};
} // namespace GameFramework
