#include "AssimpMesh.h"

#include "Logger.h"
#include "Tools.h"

bool AssimpMesh::processMesh(VkRenderData &renderData, aiMesh* mesh, const aiScene* scene, std::string assetDirectory,
    std::unordered_map<std::string, VkTextureData> &textures) {
  mMeshName = mesh->mName.C_Str();

  mTriangleCount = mesh->mNumFaces;
  mVertexCount = mesh->mNumVertices;

  Logger::log(1, "%s: -- mesh '%s' has %i faces (%i vertices)\n", __FUNCTION__, mMeshName.c_str(), mTriangleCount, mVertexCount);
  for (unsigned int i = 0; i < AI_MAX_NUMBER_OF_COLOR_SETS; ++i) {
    if (mesh->HasVertexColors(i)) {
      Logger::log(1, "%s: --- mesh has vertex colors in set %i\n", __FUNCTION__, i);
    }
  }
  if (mesh->HasNormals()) {
    Logger::log(1, "%s: --- mesh has normals\n", __FUNCTION__);
  }
  for (unsigned int i = 0; i < AI_MAX_NUMBER_OF_TEXTURECOORDS; ++i) {
    if (mesh->HasTextureCoords(i)) {
      Logger::log(1, "%s: --- mesh has texture cooords in set %i\n", __FUNCTION__, i);
    }
  }

  aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
  if (material) {
    aiString materialName = material->GetName();
    Logger::log(1, "%s: - material found, name '%s'\n", __FUNCTION__, materialName.C_Str());

    bool texturesFound = false;
    if (mesh->mMaterialIndex >= 0) {
      // scan only for diifuse and scalar textures for a start
      std::vector<aiTextureType> supportedTexTypes = { aiTextureType_DIFFUSE, aiTextureType_SPECULAR };
      for (const auto& texType : supportedTexTypes) {
        unsigned int textureCount = material->GetTextureCount(texType);
        if (textureCount > 0) {
          Logger::log(1, "%s: -- material '%s' has %i images of type %i\n", __FUNCTION__, materialName.C_Str(), textureCount, texType);
          for (unsigned int i = 0; i < textureCount; ++i) {
            aiString textureName;
            material->GetTexture(texType, i, &textureName);

            std::string texName = textureName.C_Str();

            // Windows does understand forward slashes but Linux no backslashes
            std::replace(texName.begin(), texName.end(), '\\', '/');

            Logger::log(1, "%s: --- image %i has name '%s'\n", __FUNCTION__, i, texName.c_str());

            mMesh.textures.insert({texType, texName});
            texturesFound = true;;

            /* skip already loaded textures */
            if (textures.count(texName) > 0) {
              Logger::log(1, "%s: texture '%s' already loaded, skipping\n", __FUNCTION__, texName.c_str());
              continue;
            }

            // do not try to load internal textures
            if (!texName.empty() && texName.find("*") != 0) {
              VkTextureData newTex{};
              std::string texNameWithPath = assetDirectory + '/' + texName;
              if (!Texture::loadTexture(renderData, newTex, texNameWithPath)) {
                Logger::log(1, "%s error: could not load texture file '%s', skipping\n", __FUNCTION__, texNameWithPath.c_str());
                Texture::cleanup(renderData, newTex);
                continue;
              }

              textures.insert({texName, newTex});
            }
          }
        }
      }
    }

    aiColor4D baseColor(0.0f, 0.0f, 0.0f, 1.0f);
    if (material->Get(AI_MATKEY_COLOR_DIFFUSE, baseColor) == aiReturn_SUCCESS && !texturesFound) {
      mBaseColor = glm::vec4(baseColor.r, baseColor.g, baseColor.b, baseColor.a);
      mMesh.usesPBRColors = true;
    }
  }

  for (unsigned int i = 0; i < mVertexCount; ++i) {
    VkVertex vertex;
    vertex.position.x = mesh->mVertices[i].x;
    vertex.position.y = mesh->mVertices[i].y;
    vertex.position.z = mesh->mVertices[i].z;
    vertex.position.w = 1.0f;

    if (mesh->HasVertexColors(0)) {
      vertex.color.r = mesh->mColors[0][i].r;
      vertex.color.g = mesh->mColors[0][i].g;
      vertex.color.b = mesh->mColors[0][i].b;
      vertex.color.a = mesh->mColors[0][i].a;
    } else {
      if (mMesh.usesPBRColors) {
        vertex.color = mBaseColor;
      } else {
        vertex.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
      }
    }

    if (mesh->HasNormals()) {
      vertex.normal.x = mesh->mNormals[i].x;
      vertex.normal.y = mesh->mNormals[i].y;
      vertex.normal.z = mesh->mNormals[i].z;
      vertex.normal.w = 1.0f;
    } else {
      vertex.normal = glm::vec4(0.0f);
    }

    if (mesh->HasTextureCoords(0)) {
      vertex.uv.x = mesh->mTextureCoords[0][i].x;
      vertex.uv.y = mesh->mTextureCoords[0][i].y;
    } else {
      vertex.uv = glm::vec2(0.0f);
    }

    mMesh.vertices.emplace_back(vertex);
  }

  for (unsigned int i = 0; i < mTriangleCount; ++i) {
    aiFace face = mesh->mFaces[i];
    mMesh.indices.push_back(face.mIndices[0]);
    mMesh.indices.push_back(face.mIndices[1]);
    mMesh.indices.push_back(face.mIndices[2]);
  }

  return true;
}

std::vector<uint32_t> AssimpMesh::getIndices() {
  return mMesh.indices;
}

VkMesh AssimpMesh::getMesh() {
  return mMesh;
}

std::string AssimpMesh::getMeshName() {
  return mMeshName;
}

unsigned int AssimpMesh::getTriangleCount() {
  return mTriangleCount;
}

unsigned int AssimpMesh::getVertexCount() {
  return mVertexCount;
}
