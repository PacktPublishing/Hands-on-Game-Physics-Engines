#include "CollisionHandler.h"

#include <vector>
#include <utility>

#include "Logger.h"

void CollisionHander::findCollisionCandidates(ModelAndInstanceData& mModelInstData) {
  std::vector<int> allInstanceIDs{};
  allInstanceIDs.reserve(mModelInstData.miAssimpInstances.size() - 1);

  mCollisionCandidatePairs.clear();
  mCollisionCandidatePairs.reserve(mModelInstData.miAssimpInstances.size() - 1);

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

  for (const auto& pair : mCollisionCandidatePairs) {
    mFirstInstance = mModelInstData.miAssimpInstances.at(pair.first);
    mFirstCollShape = mFirstInstance->getCollisionShape();

    mSecondInstance = mModelInstData.miAssimpInstances.at(pair.second);
    mScondCollShape = mSecondInstance->getCollisionShape();

    // nothing to do if one of the collision shapes is undefined
    if (mFirstCollShape == collisionShape::none || mScondCollShape == collisionShape::none) {
      continue;
    }
    mFirstSettings = mFirstInstance->getInstanceSettings();
    mFirstWorldPos = mFirstSettings.isWorldPosition;
    mFirstIndexPos = mFirstSettings.isInstanceIndexPosition;

    mSecondSettings = mSecondInstance->getInstanceSettings();
    mSecondWorldPos = mSecondSettings.isWorldPosition;
    mSecondIndexPos = mSecondSettings.isInstanceIndexPosition;

    glm::vec3 axisDisplayOffset = (mFirstWorldPos + mSecondWorldPos) / 2.0f;

    // reset all values
    mOverlayDetected = false;
    mFirstMin = FLT_MAX;
    mFirstMax = -FLT_MAX;
    mSecondMin = FLT_MAX;
    mSecondMax = -FLT_MAX;

    // check collision shape pairs
    if (mFirstCollShape == collisionShape::sphere && mScondCollShape == collisionShape::sphere) {
      // sphere center to sphere center

      glm::vec3 axis = glm::normalize(mSecondWorldPos - mFirstWorldPos);

      addDebugLine(
        axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
        axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
        redTransparent);

      float firstCenterProjected = glm::dot(axis, mFirstWorldPos);
      float secondCenterProjected = glm::dot(axis, mSecondWorldPos);

      float firstRadius = mFirstInstance->getRadius();
      float secondRadius = mSecondInstance->getRadius();

      mFirstMin = firstCenterProjected - firstRadius;
      mFirstMax = firstCenterProjected + firstRadius;

      mSecondMin = secondCenterProjected - secondRadius;
      mSecondMax = secondCenterProjected + secondRadius;

      addDebugLine(
        mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * firstRadius,
        mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f - axis * firstRadius,
        green);

      addDebugLine(
        mSecondWorldPos + mAxisDisplayHeightOffset * 1.02f + axis * secondRadius,
        mSecondWorldPos + mAxisDisplayHeightOffset * 1.02f - axis * secondRadius,
        green);

      mModelInstData.miNumCollisionAxes += 1;

      /* we need to check only this case here - axis will turn around when the objects swap places */
      if ((mFirstMin - mSecondMax > 0) || (mSecondMin - mFirstMax > 0)) {
        continue;
      } else {
        mOverlayDetected = true;

        addDebugLine(
          mSecondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(mSecondMin, mFirstMin) - secondCenterProjected),
          mFirstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(mFirstMax, mSecondMax) - firstCenterProjected),
          red);

        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(mFirstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(mSecondIndexPos);
      }
    } else if (mFirstCollShape != mScondCollShape) {
      bool overlayOnAllAxes = true;
      // can only be sphere/cube

      // we want to have the cube as first instance
      if (mFirstCollShape == collisionShape::sphere) {
        std::swap(mFirstInstance, mSecondInstance);
        std::swap(mFirstSettings, mSecondSettings);
        std::swap(mFirstWorldPos, mSecondWorldPos);
        std::swap(mFirstIndexPos, mSecondIndexPos);
      }

      std::vector<glm::vec3> axesToCheck = mFirstInstance->getInstanceAxes();

      float sphereRadius = mSecondInstance->getRadius();

      // sphere center to nearest vertex of cube
      std::vector<glm::vec3> cornerPosistions = mFirstInstance->getVertexPositionsNearestTo(mSecondWorldPos);

      // check for nearest corner intersection
      glm::vec3 nearestCornerPos = cornerPosistions.at(0);
      glm::vec3 spherePos = mSecondWorldPos;
      glm::vec3 cornerAxis = glm::normalize(spherePos - nearestCornerPos);

      axesToCheck.push_back(cornerAxis);

      addDebugLine(
        mSecondWorldPos + mAxisDisplayHeightOffset * 1.02f + cornerAxis * sphereRadius,
        mSecondWorldPos + mAxisDisplayHeightOffset * 1.02f - cornerAxis * sphereRadius,
        lightGreenTransparent);

      // check for nearest edge intersection
      glm::vec3 secondNearestCornerPos = cornerPosistions.at(1);
      glm::vec3 nearestEdgeAxis = glm::normalize(secondNearestCornerPos - nearestCornerPos);

      addDebugLine(
        nearestCornerPos + mAxisDisplayHeightOffset,
        secondNearestCornerPos + mAxisDisplayHeightOffset,
        white);

      float projectedDistance = glm::dot(nearestEdgeAxis, nearestCornerPos - mSecondWorldPos);
      glm::vec3 footPoint = nearestCornerPos - nearestEdgeAxis * projectedDistance;
      glm::vec3 sphereToEdgeAxis = glm::normalize(footPoint - mSecondWorldPos);

      addDebugLine(
        mAxisDisplayHeightOffset + footPoint,
        mAxisDisplayHeightOffset + footPoint - sphereToEdgeAxis,
        white);

      axesToCheck.push_back(sphereToEdgeAxis);

      mModelInstData.miNumCollisionAxes += axesToCheck.size();

      for (const auto& axis : axesToCheck) {
        std::tie(mFirstMin, mFirstMax) = mFirstInstance->getMinMaxProjectedOnAxis(axis);

        float cubeCenterProjected = glm::dot(axis, mFirstWorldPos);
        float sphereCenterProjected = glm::dot(axis, mSecondWorldPos);

        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          greenTransparent);

        addDebugLine(
          mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mFirstMin - cubeCenterProjected),
          mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mFirstMax - cubeCenterProjected),
          cyan);

        mSecondMin = sphereCenterProjected - sphereRadius;
        mSecondMax = sphereCenterProjected + sphereRadius;

        if ((mFirstMin - mSecondMax > 0) || (mSecondMin - mFirstMax > 0)) {
          overlayOnAllAxes = false;
        } else {
          addDebugLine(
            mFirstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(mFirstMax, mSecondMax) - cubeCenterProjected),
            mFirstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(mSecondMin, mFirstMin) - cubeCenterProjected),
            red);
        }
      }

      if (overlayOnAllAxes) {
        mOverlayDetected = true;

        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(mFirstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(mSecondIndexPos);
      }
    } else {
      bool overlayOnAllAxes = true;
      // must be cube/cube at this point

      std::vector<glm::vec3> firstAxes = mFirstInstance->getInstanceAxes();
      std::vector<glm::vec3> secondAxes = mSecondInstance->getInstanceAxes();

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
        std::tie(mFirstMin, mFirstMax) = mFirstInstance->getMinMaxProjectedOnAxis(axis);
        std::tie(mSecondMin, mSecondMax) = mSecondInstance->getMinMaxProjectedOnAxis(axis);

        float firstCubeCenterProjected = glm::dot(axis, mFirstWorldPos);
        float secondCubeCenterProjected = glm::dot(axis, mSecondWorldPos);

        addDebugLine(
          axisDisplayOffset + mAxisDisplayHeightOffset + 2.0f * axis,
          axisDisplayOffset + mAxisDisplayHeightOffset - 2.0f * axis,
          greenTransparent);

        addDebugLine(
          mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mFirstMin - firstCubeCenterProjected),
          mFirstWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mFirstMax - firstCubeCenterProjected),
          cyanTransparent);

        addDebugLine(
          mSecondWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mSecondMin - secondCubeCenterProjected),
          mSecondWorldPos + mAxisDisplayHeightOffset * 1.01f + axis * (mSecondMax - secondCubeCenterProjected),
          pinkTransparent);

        if ((mFirstMin - mSecondMax > 0) || (mSecondMin - mFirstMax > 0)) {
          overlayOnAllAxes = false;
        } else {
          addDebugLine(
            mFirstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(mFirstMax, mSecondMax) - firstCubeCenterProjected),
            mFirstWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(mSecondMin, mFirstMin) - firstCubeCenterProjected),
            red);

          addDebugLine(
            mSecondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::min(mFirstMax, mSecondMax) - secondCubeCenterProjected),
            mSecondWorldPos + mAxisDisplayHeightOffset * 1.015f + axis * (std::max(mSecondMin, mFirstMin) - secondCubeCenterProjected),
            red);
        }
      }

      if (overlayOnAllAxes) {
        mOverlayDetected = true;

        mModelInstData.miNumCollisions++;
        mModelInstData.miCollidingInstanceIds.insert(mFirstIndexPos);
        mModelInstData.miCollidingInstanceIds.insert(mSecondIndexPos);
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
