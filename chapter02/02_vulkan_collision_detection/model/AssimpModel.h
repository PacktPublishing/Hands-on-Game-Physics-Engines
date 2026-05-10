/* Assimp model, ready to draw */
#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <unordered_map>
#include <tuple>

#include <glm/glm.hpp>

#include "Texture.h"
#include "AssimpMesh.h"
#include "AssimpNode.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ShaderStorageBuffer.h"
#include "ModelSettings.h"

#include "VkRenderData.h"

class AssimpModel {
  public:
    bool loadModel(VkRenderData &renderData, std::string modelFilename, unsigned int extraImportFlags = 0);
    glm::mat4 getRootTranformationMatrix();

    void draw(VkRenderData &renderData, bool selectionModeActive);
    void drawInstanced(VkRenderData &renderData, uint32_t instanceCount, bool selectionModeActive);

    void drawWireframe(VkRenderData &renderData);

    unsigned int getTriangleCount();

    std::string getModelFileName();
    std::string getModelFileNamePath();

    std::vector<glm::vec3> getVertexPositionsNearestTo(glm::mat4 instanceMatrix, glm::vec3 position);
    std::pair<float, float> getMinMaxProjectedOnAxis(glm::mat4 instanceMatrix, glm::vec3 normalizedAxis);

    collisionShape getCollisionShape();
    float getRadius(glm::mat4 instanceScaleMatrix);

    void setModelSettings(ModelSettings settings);
    ModelSettings getModelSettings();

    const std::vector<std::shared_ptr<AssimpNode>>& getNodeList();
    const std::unordered_map<std::string, std::shared_ptr<AssimpNode>>& getNodeMap();

    void cleanup(VkRenderData &renderData);

private:
    void processNode(VkRenderData &renderData, std::shared_ptr<AssimpNode> node, aiNode* aNode, const aiScene* scene, std::string assetDirectory);

    unsigned int mTriangleCount = 0;
    unsigned int mVertexCount = 0;

    /* store the root node for direct access */
    std::shared_ptr<AssimpNode> mRootNode = nullptr;
    /* a map to find the node by name */
    std::unordered_map<std::string, std::shared_ptr<AssimpNode>> mNodeMap{};
    /* and a 'flat' map to keep the order of insertation  */
    std::vector<std::shared_ptr<AssimpNode>> mNodeList{};

    std::vector<VkMesh> mModelMeshes{};
    std::vector<VkVertexBufferData> mVertexBuffers{};
    std::vector<VkIndexBufferData> mIndexBuffers{};

    // map textures to external or internal texture names
    std::unordered_map<std::string, VkTextureData> mTextures{};
    VkTextureData mPlaceholderTexture{};
    VkTextureData mWhiteTexture{};

    glm::mat4 mRootTransformMatrix = glm::mat4(1.0f);

    ModelSettings mModelSettings{};
};
