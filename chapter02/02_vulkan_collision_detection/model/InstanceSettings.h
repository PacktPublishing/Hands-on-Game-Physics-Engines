/* model specific settings */
#pragma once

#include <string>
#include <vector>
#include <memory>
#include <glm/glm.hpp>

#include "Enums.h"

struct InstanceSettings {
  std::string isModelFile;

  glm::vec3 isWorldPosition = glm::vec4(0.0f);
  glm::vec3 isWorldRotation = glm::vec3(0.0f);
  float isScale = 1.0f;
  bool isSwapYZAxis = false;

  int isInstanceIndexPosition = -1;
};
