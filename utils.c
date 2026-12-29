#include "utils.h"
#include <SDL3/SDL_stdinc.h>


SDL_GPUShader* LoadShader(
	SDL_GPUDevice* device,
 	const char* location,
 	SDL_GPUShaderStage stage,
 	Uint32 samplerCount,
 	Uint32 uniformBufferCount,
 	Uint32 storageBufferCount,
 	Uint32 storageTextureCount
)
{
	size_t shaderCodeSize;
	void* shaderCode = SDL_LoadFile(location, &shaderCodeSize);

	SDL_GPUShaderCreateInfo shaderInfo = {}; 
	shaderInfo.code = (Uint8*)shaderCode;
	shaderInfo.code_size = shaderCodeSize;
	shaderInfo.entrypoint = "main";
	shaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
	shaderInfo.stage = stage;
	shaderInfo.num_samplers = samplerCount;
	shaderInfo.num_storage_buffers = storageBufferCount;
	shaderInfo.num_storage_textures = storageTextureCount;
	shaderInfo.num_uniform_buffers = uniformBufferCount;
	SDL_GPUShader* shader = SDL_CreateGPUShader(device, &shaderInfo);

	SDL_free(shaderCode);

	return shader;
}


SDL_Surface* LoadImage(const char* imageFilename, int desiredChannels)
{
	const char* BasePath = SDL_GetBasePath();
	char fullPath[256];
	SDL_Surface *result;
	SDL_PixelFormat format;

	SDL_snprintf(fullPath, sizeof(fullPath), "%s/%s", BasePath, imageFilename);

	result = SDL_LoadBMP(fullPath);
	if (result == NULL)
	{
		SDL_Log("Failed to load BMP: %s", SDL_GetError());
		return NULL;
	}

	if (desiredChannels == 4)
	{
		format = SDL_PIXELFORMAT_ABGR8888;
	}
	else
	{
		SDL_assert(!"Unexpected desiredChannels");
		SDL_DestroySurface(result);
		return NULL;
	}
	if (result->format != format)
	{
		SDL_Surface *next = SDL_ConvertSurface(result, format);
		SDL_DestroySurface(result);
		result = next;
	}

	return result;
}

Matrix4x4 Matrix4x4_CreateOrthographicOffCenter(
	float left,
	float right,
	float bottom,
	float top,
	float zNearPlane,
	float zFarPlane
) {
	return (Matrix4x4) {
		2.0f / (right - left), 0, 0, 0,
		0, 2.0f / (top - bottom), 0, 0,
		0, 0, 1.0f / (zNearPlane - zFarPlane), 0,
		(left + right) / (left - right), (top + bottom) / (bottom - top), zNearPlane / (zNearPlane - zFarPlane), 1
	};
}