#ifndef UTILS_H
#define UTILS_H

#include <SDL3/SDL.h>

typedef struct Matrix4x4
{
	float m11, m12, m13, m14;
	float m21, m22, m23, m24;
	float m31, m32, m33, m34;
	float m41, m42, m43, m44;
} Matrix4x4;

SDL_GPUShader* LoadShader(SDL_GPUDevice* device, const char* location, SDL_GPUShaderStage stage, Uint32 samplerCount, Uint32 uniformBufferCount, Uint32 storageBufferCount, Uint32 storageTextureCount);
SDL_Surface* LoadImage(const char* imageFilename, int desiredChannels);
Matrix4x4 Matrix4x4_CreateOrthographicOffCenter(float left,	float right, float bottom, float top, float zNearPlane, float zFarPlane);

#endif