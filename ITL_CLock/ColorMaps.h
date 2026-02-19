#pragma once
#include <Arduino.h>

enum class ColorMapKind : uint8_t {
  Jet, Hot, Cool, Spring, Summer, Autumn, Winter, Gray, Bone, Copper, Pink
};

struct Rgb888 { uint8_t r,g,b; };

class IColorMap
{
public:
  virtual ~IColorMap() = default;
  virtual uint16_t Map565(float v) const = 0;
};

class BuiltInColorMaps
{
public:
  static uint16_t Map565(ColorMapKind kind, float v);
};
