#version 460 core
layout (location = 0) in vec4 aPos;
layout (location = 1) in vec4 aColor;
layout (location = 2) in vec4 aNormal;
layout (location = 3) in vec2 aUV;

layout (location = 0) out vec4 color;
layout (location = 1) out vec4 normal;
layout (location = 2) out vec2 texCoord;
layout (location = 3) out float selectInfo;

layout (push_constant) uniform Constants {
  uint modelStride;
  uint worldPosOffset;
  uint skinMatrixOffset;
};

layout (std140, set = 1, binding = 0) uniform Matrices {
  mat4 view;
  mat4 projection;
};

layout (std430, set = 1, binding = 1) readonly restrict buffer WorldPosMatrices {
  mat4 worldPosMat[];
};

layout (std430, set = 1, binding = 2) readonly restrict buffer InstanceSelected {
  vec2 selected[];
};

void main() {

  mat4 modelMat = worldPosMat[gl_InstanceIndex + worldPosOffset];
  gl_Position = projection * view * modelMat * aPos;

  color = aColor * selected[gl_InstanceIndex + worldPosOffset].x;
  /* draw the instance always on top when highlighted, helps to find it better */
  if (selected[gl_InstanceIndex + worldPosOffset].x != 1.0f) {
    gl_Position.z -= 1.0f;
  }

  normal = transpose(inverse(modelMat)) * aNormal;
  texCoord = aUV;

  /* we need vertex id only (z -> y) */
  selectInfo = selected[gl_InstanceIndex + worldPosOffset].y;
}
