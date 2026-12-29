#include "main.h"

SDL_Window* window;
SDL_GPUDevice* device;
SDL_GPUGraphicsPipeline* renderPipeline;
SDL_GPUTexture* texture;
SDL_GPUSampler* sampler;
SDL_GPUTransferBuffer* spriteDataTransferBuffer;
SDL_GPUBuffer* spriteDataBuffer;

static const Uint32 SPRITE_COUNT = 8192;

static float uCoords[4] = { 0.0f, 0.5f, 0.0f, 0.5f };
static float vCoords[4] = { 0.0f, 0.0f, 0.5f, 0.5f };

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
	//INIT SDL
	if(!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_Log("SDL :: INIT :: FAIL TO INIT SDL\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	//CREATE WINDOW
	window = SDL_CreateWindow("RAVIOLIIIIII", 800, 600, SDL_WINDOW_RESIZABLE);
	if(!window)
	{
		SDL_Log("SDL :: INIT :: FAIL TO CREATE WINDOW\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	//CREATE DEVICE
	device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
	if(!device)
	{
		SDL_Log("SDL :: INIT :: FAIL TO CREATE GPU DEVICE\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	//CLAIM WINDOW
	SDL_ClaimWindowForGPUDevice(device, window);

	
	//SET PRESENT MODE DEPENDING ON USER PARAMETERS
	SDL_GPUPresentMode presentMode = SDL_GPU_PRESENTMODE_VSYNC;
	if(SDL_WindowSupportsGPUPresentMode(
		device,
		window,
	  	SDL_GPU_PRESENTMODE_IMMEDIATE
  	))
	{
		presentMode = SDL_GPU_PRESENTMODE_IMMEDIATE;
	}else if(SDL_WindowSupportsGPUPresentMode(
		device, 
		window, 
		SDL_GPU_PRESENTMODE_MAILBOX
	))
	{
		presentMode = SDL_GPU_PRESENTMODE_MAILBOX;
	}

	SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, presentMode);

	//INIT RNG
	SDL_srand(0);

	// LOAD SHADERS
	SDL_GPUShader* vertexShader = LoadShader(device, "ravioli.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, 0, 1, 1, 0);
	SDL_GPUShader* fragmentShader = LoadShader(device, "ravioli.frag.spv", SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0, 0, 0);

	//CREATE RENDER PIPELINE
	renderPipeline = SDL_CreateGPUGraphicsPipeline(device, &(SDL_GPUGraphicsPipelineCreateInfo){
		.target_info = (SDL_GPUGraphicsPipelineTargetInfo){
			.num_color_targets = 1,
			.color_target_descriptions = (SDL_GPUColorTargetDescription[]){{
				.format = SDL_GetGPUSwapchainTextureFormat(device, window),
				.blend_state = {
					.enable_blend = true,
					.color_blend_op = SDL_GPU_BLENDOP_ADD,
					.alpha_blend_op = SDL_GPU_BLENDOP_ADD,
					.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
					.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
					.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
					.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
				}
			}}
		},
		.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
		.vertex_shader = vertexShader,
		.fragment_shader = fragmentShader
	});

	//RELEASE SHADERS
	SDL_ReleaseGPUShader(device, vertexShader);
	SDL_ReleaseGPUShader(device, fragmentShader);


	//LOAD RAVIOLI <3
	SDL_Surface* imageData = LoadImage("ravioli_atlas.bmp", 4);
	if(!imageData)
	{
		SDL_Log("SDL :: INIT :: CAN NOT LOAD IMAGE\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	//CREATE TEXTURE TRANSFER BUFFER TO LOAD IMAGE
	SDL_GPUTransferBuffer* textureTransferBuffer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo)
	{
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
		.size = imageData->w * imageData->h * 4 // 4 CHANELS
	});

	//LOAD DATA FROM IMAGE IN BUFFER
	Uint8* textureBufferPtr = SDL_MapGPUTransferBuffer(device, textureTransferBuffer, false);
	SDL_memcpy(textureBufferPtr, imageData->pixels, imageData->w * imageData->h * 4);
	SDL_UnmapGPUTransferBuffer(device, textureTransferBuffer);

	//CREATE TEXTURE TO DISPLAY IMAGE
	texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo){
		.type = SDL_GPU_TEXTURETYPE_2D,
		.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
		.width = imageData->w,
		.height = imageData->h,
		.layer_count_or_depth = 1,
		.num_levels = 1,
		.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER
	});

	// SAMPLER FOR MIPMAP IG ? OR MAYBY TO LOAD IN SHADER ? PROBABLY BOTH
	sampler = SDL_CreateGPUSampler(device, &(SDL_GPUSamplerCreateInfo){
		.min_filter = SDL_GPU_FILTER_NEAREST,
		.mag_filter = SDL_GPU_FILTER_NEAREST,
		.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
		.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
		.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
		.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
	});

	//TRANSFER BUFFER FOR INDIVIDUAL SPRITE	
	spriteDataTransferBuffer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo){
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
		.size = SPRITE_COUNT * sizeof(SpriteInstance)
	});

	//BUFFER FOR INDIVIDUAL SPRITE
	spriteDataBuffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo){
		.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
		.size = SPRITE_COUNT * sizeof(SpriteInstance)
	});

	//UPLOAD PASS FOR SPRITE
	SDL_GPUCommandBuffer* uploadCommandBuffer = SDL_AcquireGPUCommandBuffer(device);
	SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(uploadCommandBuffer);

	SDL_UploadToGPUTexture(copyPass, 
		&(SDL_GPUTextureTransferInfo){
			.transfer_buffer = textureTransferBuffer,
			.offset = 0 
		}, &(SDL_GPUTextureRegion){
			.texture = texture,
			.w = imageData->w,
			.h = imageData->h,
			.d = 1
		}, false
	);

	SDL_EndGPUCopyPass(copyPass);
	SDL_SubmitGPUCommandBuffer(uploadCommandBuffer);

	//RELEASE SOME DATA
	SDL_DestroySurface(imageData);
	SDL_ReleaseGPUTransferBuffer(device, textureTransferBuffer);

	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
	//QUIT ON WINDOW QUIT OR ESCAPE KEY
	switch (event->type) {
		case SDL_EVENT_QUIT:
			return SDL_APP_SUCCESS;
		case SDL_EVENT_KEY_DOWN:
			switch (event->key.key) {
				case SDLK_ESCAPE:
					return SDL_APP_SUCCESS;
				default:
					break;
			}
		default:
			break;
	}
	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
	//DEFINE VIEW MATRIX
	Matrix4x4 cameraMatrix = Matrix4x4_CreateOrthographicOffCenter(
		0, 800, 600, 0, //SIZE OF WINDOW
		0, -1);

	// GET COMMAND BUFFER AND SWAPCHAIN TEXTURE
	SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device);
	if(commandBuffer == NULL)
	{
		SDL_Log("SDL: DRAW :: CAN NOT ACQUIRE COMMAND BUFFER\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}
	SDL_GPUTexture* swapchainTexture;
	if(!SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window, &swapchainTexture, NULL, NULL))
	{
		SDL_Log("SDL :: DRAW :: CAN NOT ACQUIRE SWAPCHAIN TEXTURE\n%s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	if(swapchainTexture != NULL)
	{
		//MAPPING ALL RAVIOLI
		SpriteInstance* dataPtr = SDL_MapGPUTransferBuffer(device, spriteDataTransferBuffer, true);
		for(Uint32 i=0; i<SPRITE_COUNT; i++)
		{
			Sint32 ravioli = SDL_rand(4); //KIND OF RAVIOLI
			dataPtr[i].x = (float)(SDL_rand(800)); 	//XPOS
			dataPtr[i].y = (float)(SDL_rand(600)); 	//YPOS
			dataPtr[i].z = 0;						//ZPOS
			dataPtr[i].rotation = SDL_randf() * SDL_PI_F  * 2; //RANDOM ROTATION OVER 360°
			dataPtr[i].w = 32;						//SIZE OF RAVIOLI
			dataPtr[i].h = 32;						//SIZE OF RAVIOLI
			dataPtr[i].tex_u = uCoords[ravioli];	//UVCOORDS(u)
			dataPtr[i].tex_v = vCoords[ravioli];	//UVCOORDS(v)
			dataPtr[i].tex_w = 0.5f;				//HALF OF THE ATLAS
			dataPtr[i].tex_h = 0.5f;				//HALD OF THE ATLAS
			dataPtr[i].r = 1.0f;					//RED CHANEL
			dataPtr[i].g = 1.0f;					//GREEN CHANEL
			dataPtr[i].b = 1.0f;					//BLUE CHANEL
			dataPtr[i].a = 1.0f;					//ALPHA CHANEL
		}
		SDL_UnmapGPUTransferBuffer(device, spriteDataTransferBuffer);

		//UPLOAD ALL RAVIOLI ON GPU
		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_UploadToGPUBuffer(copyPass, &(SDL_GPUTransferBufferLocation){
			.transfer_buffer = spriteDataTransferBuffer,
			.offset = 0
		}, &(SDL_GPUBufferRegion){
			.buffer = spriteDataBuffer,
			.offset = 0,
			.size = SPRITE_COUNT * sizeof(SpriteInstance)
		}, true);
		SDL_EndGPUCopyPass(copyPass);

		//RENDER PASS TO DISPLAY RAVIOLI
		SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(commandBuffer,
		 &(SDL_GPUColorTargetInfo){
			 	.texture = swapchainTexture,
			 	.cycle = false,
			 	.load_op = SDL_GPU_LOADOP_CLEAR,
			 	.store_op = SDL_GPU_STOREOP_STORE,
			 	.clear_color = {.5, .5, .5, 1.0}
		 	},
		  	1,
		  	NULL
	  	);
	  	//BINDING TO RENDER PASS
	  	SDL_BindGPUGraphicsPipeline(renderPass, renderPipeline);
	  	SDL_BindGPUVertexStorageBuffers(renderPass, 0, &spriteDataBuffer, 1);
	  	SDL_BindGPUFragmentSamplers(renderPass, 0, &(SDL_GPUTextureSamplerBinding){.texture = texture, .sampler=sampler}, 1);

	  	//PUSH UNIFORM TO SHADERS
	  	SDL_PushGPUVertexUniformData(commandBuffer, 0, &cameraMatrix, sizeof(Matrix4x4));

	  	//CALL DRAW RAVIOLI YAAAAAAAAY
	  	SDL_DrawGPUPrimitives(renderPass, 6 * SPRITE_COUNT, 1, 0, 0);

	  	// END RENDER PASS
	  	SDL_EndGPURenderPass(renderPass);
	}

	//SUBMIT COMMAND; IF EVERYTHING FINE DRAW !
	SDL_SubmitGPUCommandBuffer(commandBuffer);

	return SDL_APP_CONTINUE;
}

//REALEASE AND FREE ALL REMAINING DATA
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
	SDL_ReleaseGPUGraphicsPipeline(device, renderPipeline);
	SDL_ReleaseGPUSampler(device, sampler);
	SDL_ReleaseGPUTexture(device, texture);
	SDL_ReleaseGPUTransferBuffer(device, spriteDataTransferBuffer);
	SDL_ReleaseWindowFromGPUDevice(device, window);
	SDL_DestroyWindow(window);
	SDL_DestroyGPUDevice(device);
	SDL_Quit();
}
