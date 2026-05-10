#include "AssimpInstance.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include "Logger.h"

AssimpInstance::AssimpInstance(std::shared_ptr<AssimpModel> model, glm::vec3 position, glm::vec3 rotation, float modelScale) : mAssimpModel(model) {
  if (!model) {
    Logger::log(1, "%s error: invalid model given\n", __FUNCTION__);
    return;
  }

  mInstanceSettings.isModelFile = model->getModelFileName();
  mInstanceSettings.isWorldPosition = position;
  mInstanceSettings.isWorldRotation = rotation;
  mInstanceSettings.isScale = modelScale;

  /* save model root matrix */
  mModelRootMatrix = mAssimpModel->getRootTranformationMatrix();

  updateModelRootMatrix();
}

void AssimpInstance::updateModelRootMatrix() {
  mLocalScaleMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(mInstanceSettings.isScale));

  if (mInstanceSettings.isSwapYZAxis) {
    glm::mat4 flipMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    mLocalSwapAxisMatrix = glm::rotate(flipMatrix, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
  } else {
    mLocalSwapAxisMatrix = glm::mat4(1.0f);
  }

  mLocalRotationMatrix = glm::mat4_cast(glm::quat(glm::radians(mInstanceSettings.isWorldRotation)));

  mLocalTranslationMatrix = glm::translate(glm::mat4(1.0f), mInstanceSettings.isWorldPosition);

  mLocalTransformMatrix = mLocalTranslationMatrix * mLocalRotationMatrix * mLocalSwapAxisMatrix * mLocalScaleMatrix;
  mInstanceRootMatrix = mLocalTransformMatrix * mModelRootMatrix;
}


std::shared_ptr<AssimpModel> AssimpInstance::getModel() {
  return mAssimpModel;
}

glm::vec3 AssimpInstance::getWorldPosition() {
  return mInstanceSettings.isWorldPosition;
}

glm::mat4 AssimpInstance::getWorldTransformMatrix() {
  return mInstanceRootMatrix;
}

void AssimpInstance::setTranslation(glm::vec3 position) {
  mInstanceSettings.isWorldPosition = position;
  updateModelRootMatrix();
}

void AssimpInstance::setRotation(glm::vec3 rotation) {
  mInstanceSettings.isWorldRotation = rotation;
  updateModelRootMatrix();
}

void AssimpInstance::setScale(float scale) {
  mInstanceSettings.isScale = scale;
  updateModelRootMatrix();
}

void AssimpInstance::setSwapYZAxis(bool value) {
  mInstanceSettings.isSwapYZAxis = value;
  updateModelRootMatrix();
}

glm::vec3 AssimpInstance::getRotation() {
  return mInstanceSettings.isWorldRotation;
}

glm::vec3 AssimpInstance::getTranslation() {
  return mInstanceSettings.isWorldPosition;
}

float AssimpInstance::getScale() {
  return mInstanceSettings.isScale;
}

bool AssimpInstance::getSwapYZAxis() {
  return mInstanceSettings.isSwapYZAxis;
}

void AssimpInstance::setInstanceSettings(InstanceSettings settings) {
  mInstanceSettings = settings;
  updateModelRootMatrix();
}

InstanceSettings AssimpInstance::getInstanceSettings() {
  return mInstanceSettings;
}

std::vector<glm::vec3> AssimpInstance::getInstanceAxes() {
  std::vector<glm::vec3> axes{};

  collisionShape collShape = mAssimpModel->getCollisionShape();

  switch(collShape) {
    case collisionShape::none:
      break;

    case collisionShape::sphere:
      break;

    case collisionShape::cube:
      axes.push_back(glm::normalize(glm::vec3(mLocalRotationMatrix * glm::vec4(1.0, 0.0, 0.0, 1.0f))));
      axes.push_back(glm::normalize(glm::vec3(mLocalRotationMatrix * glm::vec4(0.0, 1.0, 0.0, 1.0f))));
      axes.push_back(glm::normalize(glm::vec3(mLocalRotationMatrix * glm::vec4(0.0, 0.0, 1.0, 1.0f))));
      break;

    default:
      Logger::log(1, "%s error: unknown collision shape %i\n", __FUNCTION__, static_cast<int>(collShape));
      break;
  }

  return axes;
}

std::vector<glm::vec3> AssimpInstance::getVertexPositionsNearestTo(glm::vec3 position) {
  return mAssimpModel->getVertexPositionsNearestTo(mLocalTransformMatrix, position);
}

std::pair<float, float> AssimpInstance::getMinMaxProjectedOnAxis(glm::vec3 normaizedAxis) {
  return mAssimpModel->getMinMaxProjectedOnAxis(mLocalTransformMatrix, normaizedAxis);
}

collisionShape AssimpInstance::getCollisionShape() {
  return mAssimpModel->getCollisionShape();
}

float AssimpInstance::getRadius() {
  return mAssimpModel->getRadius(mLocalScaleMatrix);
}
