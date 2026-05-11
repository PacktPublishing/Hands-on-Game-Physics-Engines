#pragma once

#include <tuple>
#include <vector>

#include "VkRenderData.h"
#include "ModelAndInstanceData.h"

class CollisionHander {
  public:
    void findCollisionCandidates(ModelAndInstanceData &mModelInstData);
    void checkForCollisions(ModelAndInstanceData &mModelInstData);
    int generateContacts(ModelAndInstanceData &mModelInstData);
    int updateVelocities(ModelAndInstanceData &mModelInstData);

    VkLineMesh getAxesDebugLines();

  private:
    std::vector<std::pair<int, int>> mCollisionCandidatePairs{};

    VkLineMesh mAxesDebugLines{};

    glm::vec4 red = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    glm::vec4 green = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    glm::vec4 white = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 cyan = glm::vec4(0.0f, 1.0f, 0.2f, 1.0f);

    glm::vec4 redTransparent = glm::vec4(1.0f, 0.0f, 0.0f, 0.25f);
    glm::vec4 greenTransparent = glm::vec4(0.0f, 1.0f, 0.0f, 0.25f);
    glm::vec4 blueTransparent = glm::vec4(0.0f, 0.0f, 1.0f, 0.25f);
    glm::vec4 cyanTransparent = glm::vec4(0.0f, 0.5f, 1.0f, 0.25f);
    glm::vec4 purpleTransparent = glm::vec4(0.5f, 0.0f, 1.0f, 0.25f);
    glm::vec4 pinkTransparent = glm::vec4(1.0f, 0.0f, 0.2f, 0.25f);
    glm::vec4 lightGreenTransparent = glm::vec4(0.5f, 1.0f, 0.5f, 0.25f);

    glm::vec3 mAxisDisplayHeightOffset = glm::vec3(0.5f, 5.0f, 0.05f);

    void addDebugLine(glm::vec3 start, glm::vec3 end, glm::vec4 color);
};
