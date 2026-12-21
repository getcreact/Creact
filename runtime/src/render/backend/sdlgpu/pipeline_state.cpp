#include "render/backend/sdlgpu/pipeline_state.h"

namespace creact {
    namespace {
        SDL_GPUBlendFactor sdlBlendFactor(BlendFactor factor) {
            switch (factor) {
                case BlendFactor::One: return SDL_GPU_BLENDFACTOR_ONE;
                case BlendFactor::OneMinusSrcColor: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
                case BlendFactor::DstColor: return SDL_GPU_BLENDFACTOR_DST_COLOR;
                case BlendFactor::OneMinusSrcAlpha: break;
            }

            return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        }

        SDL_GPUColorTargetBlendState premultipliedAlpha(bool enabled, BlendMode mode) {
            const BlendEquation eq = blendEquation(mode);
            SDL_GPUColorTargetBlendState blend{};
            blend.enable_blend = enabled;
            blend.src_color_blendfactor = sdlBlendFactor(eq.srcColor);
            blend.dst_color_blendfactor = sdlBlendFactor(eq.dstColor);
            blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
            blend.src_alpha_blendfactor = sdlBlendFactor(eq.srcAlpha);
            blend.dst_alpha_blendfactor = sdlBlendFactor(eq.dstAlpha);
            blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

            return blend;
        }
    }

    void PipelineShaders::release(SDL_GPUDevice *device) {
        if (vertex) SDL_ReleaseGPUShader(device, vertex);

        if (fragment) SDL_ReleaseGPUShader(device, fragment);

        vertex = nullptr;
        fragment = nullptr;
    }

    SDL_GPUGraphicsPipeline *createPipeline(SDL_GPUDevice *device, const PipelineShaders &shaders,
                                            uint32_t targetFormat, bool premultipliedBlend,
                                            const SDL_GPUVertexInputState &vertexInput, BlendMode mode) {
        SDL_GPUColorTargetDescription colorTarget{};
        colorTarget.format = static_cast<SDL_GPUTextureFormat>(targetFormat);
        colorTarget.blend_state = premultipliedAlpha(premultipliedBlend, mode);

        SDL_GPUGraphicsPipelineCreateInfo info{};
        info.vertex_shader = shaders.vertex;
        info.fragment_shader = shaders.fragment;
        info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        info.vertex_input_state = vertexInput;
        info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        info.target_info.color_target_descriptions = &colorTarget;
        info.target_info.num_color_targets = 1;

        return SDL_CreateGPUGraphicsPipeline(device, &info);
    }

    SDL_GPUSampler *createLinearClampSampler(SDL_GPUDevice *device) {
        SDL_GPUSamplerCreateInfo info{};
        info.min_filter = SDL_GPU_FILTER_LINEAR;
        info.mag_filter = SDL_GPU_FILTER_LINEAR;
        info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
        info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

        return SDL_CreateGPUSampler(device, &info);
    }
}
