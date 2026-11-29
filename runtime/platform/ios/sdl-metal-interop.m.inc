
/* nativ's addition to SDL's Metal GPU driver (appended to src/gpu/metal/SDL_gpu_metal.m by setup-toolchain.sh): the raw Metal
 * objects behind SDL GPU's wrappers, for runtime/gfx/gfx_metalfx.m (MetalFX rides SDL's own command buffer). Not SDL API. */
#ifdef SDL_GPU_METAL
#pragma GCC visibility push(default)
void *SDL_METAL_TextureHandle(SDL_GPUTexture *texture)
{
    MetalTextureContainer *c = (MetalTextureContainer *)texture;
    return (c && c->activeTexture) ? (__bridge void *)c->activeTexture->handle : NULL;
}
void *SDL_METAL_DeviceHandle(SDL_GPUDevice *device)
{
    MetalRenderer *r = device ? (MetalRenderer *)device->driverData : NULL;
    return r ? (__bridge void *)r->device : NULL;
}
void *SDL_METAL_CommandBufferHandle(SDL_GPUCommandBuffer *commandBuffer)
{
    MetalCommandBuffer *b = (MetalCommandBuffer *)commandBuffer;
    return b ? (__bridge void *)b->handle : NULL;
}
#pragma GCC visibility pop
#endif
