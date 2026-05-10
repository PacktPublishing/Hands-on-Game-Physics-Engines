#pragma once

#include <string>

#include "Enums.h"

struct ModelSettings {
  std::string msModelFilenamePath;
  std::string msModelFilename;

  collisionShape msCollisionShape = collisionShape::none;
};
