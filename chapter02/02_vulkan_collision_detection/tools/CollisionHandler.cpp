#include "CollisionHandler.h"

#include <utility>
#include <memory>

#include "Enums.h"
#include "InstanceSettings.h"
#include "AssimpModel.h"
#include "AssimpInstance.h"

#include "Logger.h"

void CollisionHander::findCollisionCandidates(ModelAndInstanceData& mModelInstData) {
  mCollisionCandidatePairs.clear();
  mCollisionCandidatePairs.reserve(mModelInstData.miAssimpInstances.size() - 1);

  // start at index 1 because index zero contains a dummy/null instance
  for (size_t i = 1; i < mModelInstData.miAssimpInstances.size(); ++i) {
    for (size_t j = i + 1; j < mModelInstData.miAssimpInstances.size(); ++j) {
      mCollisionCandidatePairs.emplace_back(i, j);
    }
  }

  mModelInstData.miNumCollisionCandidatePairs = mCollisionCandidatePairs.size();
}

void CollisionHander::checkForCollisions(ModelAndInstanceData& mModelInstData) {
  mAxesDebugLines.vertices.clear();
  mModelInstData.miNumCollisionAxes = 0;
  mModelInstData.miNumCollisions = 0;
  mModelInstData.miCollidingInstanceIds.clear();

  std::shared_ptr<AssimpInstance> firstInstance = nullptr;
  std::shared_ptr<AssimpInstance> secondInstance = nullptr;

  for (const auto& pair : mCollisionCandidatePairs) {
    firstInstance = mModelInstData.miAssimpInstances.at(pair.first);
    collisionShape firstCollShape = firstInstance->getCollisionShape();

    secondInstance = mModelInstData.miAssimpInstances.at(pair.second);
    collisionShape secondCollShape = secondInstance->getCollisionShape();

    // nothing to do if one of the collision shapes is undefined
    if (firstCollShape == collisionShape::none || secondCollShape == collisionShape::none) {
      continue;
    }

    InstanceSettings firstSettings = firstInstance->getInstanceSettings();
    glm::vec3 firstWorldPos = firstSettings.isWorldPosition;
    int firstIndexPos = firstSettings.isInstanceIndexPosition;

    InstanceSettings secondSettings = secondInstance->getInstanceSettings();
    glm::vec3 secondWorldPos = secondSettings.isWorldPosition;
    int secondIndexPos = secondSettings.isInstanceIndexPosition;

    glm::vec3 axisDisplayOffset = (firstWorldPos + secondWorldPos) / 2.0f;

    // reset all values
    float firstMin = FLT_MAX;
    float firstMax = -FLT_MAX;
    float secondMin = FLT_MAX;
    float secondMax = -FLT_MAX;

    // check collision shape pairs
    if (firstCollShape == collisionShape::sphere && secondCollShape == collisionShape::sphere) {
      // sphere center to sphere center

      glm::vec3 axis = glm::normalize(secondWorldPos - firstWorldPos);

      addDebugLine(
        axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
        axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
        redTransparent);

      float firstCenterProjected = glm::dot(axis, firstWorldPos);
      float firstRadius = firstInstance->getRadius();
      firstMin = firstCenterProjected - firstRadius;
      firstMax = firstCenterProjected + firstRadius;

      float secondCenterProjected = glm::dot(axis, secondWorldPos);
      float secondRadius = secondInstance->getRadius();
      secondMin = secondCenterProjected - secondRadius;
      secondMax = secondCenterProjected + secondRadius;

      addDebugLine(
        firstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * firstRadius,
        firstWorldPos + mAxisDisplayHeightOffset * 1.01f - axis * firstRadius,
        green);

      addDebugLine(
        secondWorldPos + mAxisDisplayHeightOffset * 1.02f + axis * secondRadius,
        secondWorldPos + mAxisDisplayHeightOffset * 1.02f - axis * secondRadius,
        green);

      mModelInstData.miNumCollisionAxes += 1;

      if ((firstMin - secondMax > 0) || (secondMin - firstMax > 0)) {
        continue;
      } else {
        addDebugLine(
          secondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(secondMin, firstMin) - secondCenterProjected),
          firstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(firstMax, secondMax) - firstCenterProjected),
          red);

        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(firstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(secondIndexPos);
      }
    } else if (firstCollShape != secondCollShape) {
      bool overlayOnAllAxes = true;
      // can only be sphere/cube

      // we want to have the cube as first instance
      if (firstCollShape == collisionShape::sphere) {
        std::swap(firstInstance, secondInstance);
        std::swap(firstSettings, secondSettings);
        std::swap(firstWorldPos, secondWorldPos);
        std::swap(firstIndexPos, secondIndexPos);
      }

      std::vector<glm::vec3> axesToCheck = firstInstance->getInstanceAxes();

      float sphereRadius = secondInstance->getRadius();

      // sphere center to nearest vertex of cube
      std::vector<glm::vec3> cornerPosistions = firstInstance->getVertexPositionsNearestTo(secondWorldPos);

      // check for nearest corner intersection
      glm::vec3 nearestCornerPos = cornerPosistions.at(0);
      glm::vec3 cornerAxis = glm::normalize(secondWorldPos - nearestCornerPos);

      axesToCheck.push_back(cornerAxis);

      addDebugLine(
        secondWorldPos + mAxisDisplayHeightOffset * 1.02f + cornerAxis * sphereRadius,
        secondWorldPos + mAxisDisplayHeightOffset * 1.02f - cornerAxis * sphereRadius,
        lightGreenTransparent);

      // check for nearest edge intersection
      glm::vec3 secondNearestCornerPos = cornerPosistions.at(1);
      glm::vec3 nearestEdgeAxis = glm::normalize(secondNearestCornerPos - nearestCornerPos);

      addDebugLine(
        nearestCornerPos + mAxisDisplayHeightOffset,
        secondNearestCornerPos + mAxisDisplayHeightOffset,
        white);

      float projectedDistance = glm::dot(nearestEdgeAxis, nearestCornerPos - secondWorldPos);
      glm::vec3 footPoint = nearestCornerPos - nearestEdgeAxis * projectedDistance;
      glm::vec3 sphereToEdgeAxis = glm::normalize(footPoint - secondWorldPos);

      addDebugLine(
        mAxisDisplayHeightOffset + footPoint,
        mAxisDisplayHeightOffset + footPoint - sphereToEdgeAxis,
        white);

      axesToCheck.push_back(sphereToEdgeAxis);

      mModelInstData.miNumCollisionAxes += axesToCheck.size();

      for (const auto& axis : axesToCheck) {
        std::tie(firstMin, firstMax) = firstInstance->getMinMaxProjectedOnAxis(axis);

        float cubeCenterProjected = glm::dot(axis, firstWorldPos);
        float sphereCenterProjected = glm::dot(axis, secondWorldPos);

        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          greenTransparent);

        addDebugLine(
          firstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (firstMin - cubeCenterProjected),
          firstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (firstMax - cubeCenterProjected),
          cyan);

        secondMin = sphereCenterProjected - sphereRadius;
        secondMax = sphereCenterProjected + sphereRadius;

        if ((firstMin - secondMax > 0) || (secondMin - firstMax > 0)) {
          overlayOnAllAxes = false;
        } else {
          addDebugLine(
            firstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(firstMax, secondMax) - cubeCenterProjected),
            firstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(secondMin, firstMin) - cubeCenterProjected),
            red);
        }
      }

      if (overlayOnAllAxes) {
        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(firstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(secondIndexPos);
      }
    } else {
      bool overlayOnAllAxes = true;
      // must be cube/cube at this point

      std::vector<glm::vec3> firstAxes = firstInstance->getInstanceAxes();
      std::vector<glm::vec3> secondAxes = secondInstance->getInstanceAxes();

      // first cube axes
      for (const auto& axis : firstAxes) {
        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          blueTransparent);
      }

      // second cube axes
      for (const auto& axis : secondAxes) {
        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          purpleTransparent);
      }

      std::vector<glm::vec3> crossAxes{};
      // add only axes that are not zero after cross product
      for (size_t i = 0; i < firstAxes.size(); ++i) {
        for (size_t j = 0; j < secondAxes.size(); ++j) {
          glm::vec3 crossVector = glm::cross(firstAxes.at(i), secondAxes.at(j));

          if (crossVector != glm::vec3(0.0f)) {
            crossAxes.push_back(glm::normalize(crossVector));
          }
        }
      }

      // cross products between all axes
      for (const auto &axis : crossAxes) {
        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          cyanTransparent);
      }

      std::vector<glm::vec3> axesToCheck{};
      axesToCheck.insert(axesToCheck.end(), firstAxes.begin(), firstAxes.end());
      axesToCheck.insert(axesToCheck.end(), secondAxes.begin(), secondAxes.end());
      axesToCheck.insert(axesToCheck.end(), crossAxes.begin(), crossAxes.end());

      mModelInstData.miNumCollisionAxes += axesToCheck.size();

      for (const auto& axis : axesToCheck) {
        std::tie(firstMin, firstMax) = firstInstance->getMinMaxProjectedOnAxis(axis);
        std::tie(secondMin, secondMax) = secondInstance->getMinMaxProjectedOnAxis(axis);

        float firstCubeCenterProjected = glm::dot(axis, firstWorldPos);
        float secondCubeCenterProjected = glm::dot(axis, secondWorldPos);

        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          greenTransparent);

        addDebugLine(
          firstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (firstMin - firstCubeCenterProjected),
          firstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (firstMax - firstCubeCenterProjected),
          cyanTransparent);

        addDebugLine(
          secondWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (secondMin - secondCubeCenterProjected),
          secondWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (secondMax - secondCubeCenterProjected),
          pinkTransparent);

        if ((firstMin - secondMax > 0) || (secondMin - firstMax > 0)) {
          overlayOnAllAxes = false;
        } else {
          addDebugLine(
            firstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(firstMax, secondMax) - firstCubeCenterProjected),
            firstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(secondMin, firstMin) - firstCubeCenterProjected),
            red);

          addDebugLine(
            secondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(firstMax, secondMax) - secondCubeCenterProjected),
            secondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(secondMin, firstMin) - secondCubeCenterProjected),
            red);
        }
      }

      if (overlayOnAllAxes) {
        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(firstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(secondIndexPos);
      }
    }
  }
}

VkLineMesh CollisionHander::getAxesDebugLines() {
  return mAxesDebugLines;
}

void CollisionHander::addDebugLine(glm::vec3 start, glm::vec3 end, glm::vec4 color) {
  VkLineVertex debugLineStart{};
  VkLineVertex debugLineEnd{};

  debugLineStart.position = glm::vec4(start, 1.0f);
  debugLineStart.color = color;;

  debugLineEnd.position = glm::vec4(end, 1.0f);
  debugLineEnd.color = color;

  mAxesDebugLines.vertices.push_back(debugLineStart);
  mAxesDebugLines.vertices.push_back(debugLineEnd);
}
