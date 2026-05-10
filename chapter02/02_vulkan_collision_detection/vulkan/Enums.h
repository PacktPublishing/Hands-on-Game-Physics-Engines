#pragma once
#include <cstdint>

enum class instanceEditMode : uint8_t {
  move = 0,
  rotate,
  scale
};

enum class undoRedoObjectType : uint8_t {
  changeInstance = 0,
  addInstance,
  deleteInstance,
  multiInstance,
  addModel,
  deleteModel,
  editMode,
  selection
};

enum class collisionShape : uint8_t {
  none = 0,
  sphere,
  cube
};
