#pragma once
#include <glm/glm.hpp>

#include "InstanceSettings.h"
#include "ModelSettings.h"
#include "Logger.h"

namespace YAML {
  /* support GLM types */
  template<>
  struct convert<glm::vec3> {
    static Node encode(const glm::vec3& rhs) {
      Node node;
      node.push_back(rhs.x);
      node.push_back(rhs.y);
      node.push_back(rhs.z);
      return node;
    }

    static bool decode(const Node& node, glm::vec3& rhs) {
      if(!node.IsSequence() || node.size() != 3) {
        Logger::log(1, "%s error: glm::vec3 must be a sequence and have 3 elements\n", __FUNCTION__);
        return false;
      }

      rhs.x = node[0].as<float>();
      rhs.y = node[1].as<float>();
      rhs.z = node[2].as<float>();
      return true;
    }
  };

  // read and write collisionShape
  template<>
  struct convert<collisionShape> {
    static Node encode(const collisionShape& rhs) {
      Node node;
      node = static_cast<int>(rhs);
      return node;
    }

    static bool decode(const Node& node, collisionShape& rhs) {
      try {
        rhs = static_cast<collisionShape>(node.as<int>());
      } catch (...) {
        Logger::log(1, "%s warning: could not parse collision shape, using default 'none'\n", __FUNCTION__);
        rhs = collisionShape::none;
      }
      return true;
    }
  };

  /* read and write InstanceSettings */
  template<>
  struct convert<InstanceSettings> {
    static Node encode(const InstanceSettings& rhs) {
      Node node;
      node["model-file"] = rhs.isModelFile;
      node["position"] = rhs.isWorldPosition;
      node["rotation"] = rhs.isWorldRotation;
      node["scale"] = rhs.isWorldRotation;
      node["swap-axes"] = rhs.isSwapYZAxis;
      return node;
    }

    static bool decode(const Node& node, InstanceSettings& rhs) {
      InstanceSettings defaultSettings{};
      rhs.isModelFile = node["model-file"].as<std::string>();
      try {
        rhs.isWorldPosition = node["position"].as<glm::vec3>();
      } catch (...) {
        Logger::log(1, "%s warning: could not parse position of an instance of model '%s', init with a default value\n", __FUNCTION__, rhs.isModelFile.c_str());
        rhs.isWorldPosition = defaultSettings.isWorldPosition;
      }
      try {
        rhs.isWorldRotation = node["rotation"].as<glm::vec3>();
      } catch (...) {
        Logger::log(1, "%s warning: could not parse rotation of an instance of model '%s', init with a default value\n", __FUNCTION__, rhs.isModelFile.c_str());
        rhs.isWorldRotation = defaultSettings.isWorldRotation;
      }
      try {
        rhs.isScale = node["scale"].as<float>();
      } catch (...) {
        Logger::log(1, "%s warning: could not parse scaling of an instance of model '%s', init with a default value\n", __FUNCTION__, rhs.isModelFile.c_str());
        rhs.isScale = defaultSettings.isScale;
      }
      try {
        rhs.isSwapYZAxis = node["swap-axes"].as<bool>();
      } catch (...) {
        Logger::log(1, "%s warning: could not parse Y-Z axis swapping of an instance of model '%s', init with a default value\n", __FUNCTION__, rhs.isModelFile.c_str());
        rhs.isSwapYZAxis = defaultSettings.isSwapYZAxis;
      }
      return true;
    }
  };

  // read and write ModelSettings
  template<>
  struct convert<ModelSettings> {
    static Node encode(const ModelSettings& rhs) {
      Node node;
      node["model-file"] = rhs.msModelFilenamePath;
      node["model-name"] = rhs.msModelFilename;
      node["collision-shape"] = rhs.msCollisionShape;
      return node;
    }

    static bool decode(const Node& node, ModelSettings& rhs) {
      ModelSettings defaultSettings{};
      try {
        rhs.msModelFilenamePath = node["model-file"].as<std::string>();
        rhs.msModelFilename = node["model-name"].as<std::string>();
      } catch (...) {
        Logger::log(1, "%s error: could not parse model file or model name\n", __FUNCTION__);
        return false;
      }
      try {
        rhs.msCollisionShape = node["collision-shape"].as<collisionShape>();
      } catch (...) {
        Logger::log(1, "%s warning: could not parse collision shape of an instance of model '%s', init with a default value\n", __FUNCTION__, rhs.msModelFilename.c_str());
        rhs.msCollisionShape = defaultSettings.msCollisionShape;
      }

      return true;
    }
  };
}
