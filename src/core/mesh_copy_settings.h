#pragma once
#include <cstdint>
struct MeshCopySettings {
  int count = 50;
  float extent = 100.0f;
  bool random_rotation = true;
  uint32_t seed = 42;
};