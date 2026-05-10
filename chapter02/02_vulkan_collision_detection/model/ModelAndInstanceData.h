/* separate settings file to avoid cicrula dependecies */
#pragma once

#include <string>
#include <memory>
#include <vector>
#include <unordered_map>
#include <unordered_set>

#include "Callbacks.h"

// forward declaration
class AssimpModel;
class AssimpInstance;
class AssimpSettingsContainer;

struct ModelAndInstanceData {
  std::vector<std::shared_ptr<AssimpModel>> miModelList{};
  int miSelectedModel = 0;

  std::vector<std::shared_ptr<AssimpInstance>> miAssimpInstances{};
  std::unordered_map<std::string, std::vector<std::shared_ptr<AssimpInstance>>> miAssimpInstancesPerModel{};

  int miSelectedInstance = 0;

  std::shared_ptr<AssimpSettingsContainer> miSettingsContainer{};

  size_t miNumCollisionCandidatePairs = 0;
  size_t miNumCollisionAxes = 0;
  size_t miNumCollisions = 0;

  std::unordered_set<int> miCollidingInstanceIds{};
  std::unordered_map<std::string, std::vector<int>> miWireframeInstances{};

  /* we can only delete models in Vulkan outside the command buffers,
   * so let's use a separate pending list */
  std::unordered_set<std::shared_ptr<AssimpModel>> miPendingDeleteAssimpModels{};

  std::unordered_map<collisionShape, std::string> miCollisionShapeMap{};

  /* callbacks */
  setWindowTitleCallback miSetWindowTitleFunction;
  getWindowTitleCallback miGetWindowTitleFunction;

  modelCheckCallback miModelCheckCallbackFunction;
  modelAddCallback miModelAddCallbackFunction;
  modelDeleteCallback miModelDeleteCallbackFunction;

  instanceAddCallback miInstanceAddCallbackFunction;
  instanceAddManyCallback miInstanceAddManyCallbackFunction;
  instanceDeleteCallback miInstanceDeleteCallbackFunction;
  instanceCloneCallback miInstanceCloneCallbackFunction;
  instanceCloneManyCallback miInstanceCloneManyCallbackFunction;

  instanceCenterCallback miInstanceCenterCallbackFunction;

  undoRedoCallback miUndoCallbackFunction;
  undoRedoCallback miRedoCallbackFunction;

  loadSaveCallback miSaveConfigCallbackFunction;
  loadSaveCallback miLoadConfigCallbackFunction;
};
