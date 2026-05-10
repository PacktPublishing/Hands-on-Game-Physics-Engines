#version 460 core
layout (location = 0) in vec4 aPos;
layout (location = 1) in vec4 aColor; // ignored
layout (location = 2) in vec4 aNormal; //ignored
layout (location = 3) in vec2 aUV; // ignored

layout (location = 0) out vec4 color;

layout (push_constant) uniform Constants {
  uint modelStride;
  uint worldPosOffset;
  uint skinMatrixOffset;
};

layout (std140, set = 0, binding = 0) uniform Matrices {
  mat4 view;
  mat4 projection;
};

layout (std430, set = 0, binding = 1) readonly buffer WorldPosMatrices {
  mat4 worldPosMat[];
};

void main() {
  mat4 modelMat = worldPosMat[gl_InstanceIndex + worldPosOffset];
  gl_Position = projection * view * modelMat * aPos;

  color = vec4(1.0, 0.0, 0.0, 1.0);
}
