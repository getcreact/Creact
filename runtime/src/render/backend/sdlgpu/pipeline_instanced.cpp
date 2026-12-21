#include "render/backend/sdlgpu/pipeline_instanced.h"

#include "diagnostics/log.h"
#include "render/backend/sdlgpu/gpu_buffer_upload.h"
#include "render/backend/sdlgpu/shader_loader.h"
#include "render/backend/unit_quad.h"

#include <SDL3/SDL.h>

#include <string>

namespace creact {
    namespace {
        constexpr uint32_t kMaxVertexAttributes = 16;
        constexpr uint32_t kQuadSlot = 0;
        constexpr uint32_t kInstanceSlot = 1;

        PipelineShaders loadShaders(const InstancedPipelineDesc &desc, const PipelineSource &source) {
            const std::string vertexName = std::string(desc.shaderStem) + ".vert";
            const std::string fragmentName = std::string(desc.shaderStem) + ".frag";
            const ShaderRequest vertex{vertexName.c_str(), ShaderStage::Vertex, 1, 0, source.assetsRoot, source.assets};
            const ShaderRequest fragment{fragmentName.c_str(), ShaderStage::Fragment, desc.fragmentUniforms,
                                         desc.numSamplers,     source.assetsRoot,     source.assets};

            return PipelineShaders{loadShader(source.device, vertex), loadShader(source.device, fragment)};
        }

        uint32_t instanceAttributeCountOf(const InstancedPipelineDesc &desc) {
            return desc.instanceSize / uint32_t(kInstanceAttributeBytes);
        }

        bool validLayout(const InstancedPipelineDesc &desc) {
            return desc.instanceSize % kInstanceAttributeBytes == 0 &&
                   instanceAttributeCountOf(desc) + 1 <= kMaxVertexAttributes;
        }

        class InstancedVertexInput {
        public:
            explicit InstancedVertexInput(const InstancedPipelineDesc &desc)
                : buffers_{
                      {kQuadSlot, sizeof(UnitQuadVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
                      {kInstanceSlot, desc.instanceSize, SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0},
                  },
                  instanceAttributes_(instanceAttributeCountOf(desc)) {
                attributes_[0] = SDL_GPUVertexAttribute{0, kQuadSlot, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 0};
                for (uint32_t i = 0; i < instanceAttributes_; ++i) {
                    attributes_[i + 1] = SDL_GPUVertexAttribute{
                        i + 1, kInstanceSlot, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, uint32_t(attributeOffset(i))
                    };
                }
            }

            SDL_GPUVertexInputState state() const {
                SDL_GPUVertexInputState input{};
                input.vertex_buffer_descriptions = buffers_;
                input.num_vertex_buffers = 2;
                input.vertex_attributes = attributes_;
                input.num_vertex_attributes = instanceAttributes_ + 1;

                return input;
            }

        private:
            SDL_GPUVertexBufferDescription buffers_[2];
            SDL_GPUVertexAttribute attributes_[kMaxVertexAttributes] = {};
            uint32_t instanceAttributes_;
        };
    }

    InstancedPipeline::InstancedPipeline(const InstancedPipelineDesc &desc)
        : desc_(desc), instances_(desc.shaderStem, desc.instanceSize, desc.initialCapacity) {
    }

    InstancedPipeline::~InstancedPipeline() {
        shutdown();
    }

    bool InstancedPipeline::init(const PipelineSource &source) {
        shutdown();
        if (!validLayout(desc_) || !source.device) return false;

        device_ = source.device;
        targetFormat_ = source.targetFormat;
        shaders_ = loadShaders(desc_, source);
        if (!shaders_.complete()) {
            shaders_.release(device_);
            CREACT_LOG_INFO("%s pipeline: shaders unavailable, pipeline disabled", desc_.shaderStem);
        }

        state_.shadersLoaded(shaders_.complete());

        return available();
    }

    bool InstancedPipeline::ensureBuilt() {
        return state_.ensureBuilt([this] { return build(); });
    }

    bool InstancedPipeline::build() {
        const bool built = createPipelines() && createQuadBuffers();
        shaders_.release(device_);
        if (!built) releaseGpuObjects();

        return built;
    }

    bool InstancedPipeline::createPipelines() {
        const InstancedVertexInput input(desc_);
        const size_t modes = desc_.blendModes ? kFixedFunctionBlendModeCount : 1;
        for (size_t i = 0; i < modes; ++i) {
            const BlendMode mode = static_cast<BlendMode>(i);
            pipelines_[i] = createPipeline(device_, shaders_, targetFormat_, true, input.state(), mode);
            if (!pipelines_[i]) {
                CREACT_LOG_ERROR("%s pipeline (blend mode %zu): SDL_CreateGPUGraphicsPipeline: %s", desc_.shaderStem, i,
                                 SDL_GetError());
            }
        }

        return pipelines_[blendModeIndex(BlendMode::Normal)] != nullptr;
    }

    bool InstancedPipeline::createQuadBuffers() {
        quadVertices_ = createFilledBuffer(device_, SDL_GPU_BUFFERUSAGE_VERTEX, kUnitQuadVertices,
                                           sizeof(kUnitQuadVertices));
        quadIndices_ = createFilledBuffer(device_, SDL_GPU_BUFFERUSAGE_INDEX, kUnitQuadIndices,
                                          sizeof(kUnitQuadIndices));
        if (!quadVertices_ || !quadIndices_) {
            CREACT_LOG_ERROR("%s pipeline: quad buffer upload failed: %s", desc_.shaderStem, SDL_GetError());
        }

        return quadVertices_ && quadIndices_;
    }

    void InstancedPipeline::releaseGpuObjects() {
        for (SDL_GPUGraphicsPipeline *&pipeline: pipelines_) {
            if (pipeline) SDL_ReleaseGPUGraphicsPipeline(device_, pipeline);

            pipeline = nullptr;
        }

        if (quadVertices_) SDL_ReleaseGPUBuffer(device_, quadVertices_);

        if (quadIndices_) SDL_ReleaseGPUBuffer(device_, quadIndices_);

        quadVertices_ = nullptr;
        quadIndices_ = nullptr;
        instances_.release(device_);
    }

    void InstancedPipeline::shutdown() {
        if (device_) {
            releaseGpuObjects();
            shaders_.release(device_);
        }

        state_.reset();
        device_ = nullptr;
    }

    void InstancedPipeline::uploadInstanceBytes(SDL_GPUCommandBuffer *cmd, const void *instances, size_t count) {
        if (!cmd || !instances || count == 0 || !ensureBuilt()) return;

        instances_.upload(device_, cmd, instances, count);
    }

    void InstancedPipeline::submit(SDL_GPURenderPass *pass, size_t firstInstance, size_t count) {
        submit(pass, std::span<const SDL_GPUTextureSamplerBinding>(), firstInstance, count);
    }

    void InstancedPipeline::submit(SDL_GPURenderPass *pass, SDL_GPUTexture *texture, SDL_GPUSampler *sampler,
                                   size_t firstInstance, size_t count, BlendMode blend) {
        const SDL_GPUTextureSamplerBinding binding{texture, sampler};
        submit(pass, std::span(&binding, 1), firstInstance, count, blend);
    }

    void InstancedPipeline::submit(SDL_GPURenderPass *pass, std::span<const SDL_GPUTextureSamplerBinding> samplers,
                                   size_t firstInstance, size_t count, BlendMode blend) {
        if (!ready() || !pass || count == 0 || !instances_.holds(firstInstance, count)) return;

        if (samplers.size() != desc_.numSamplers) return;

        for (const SDL_GPUTextureSamplerBinding &binding: samplers) {
            if (!binding.texture || !binding.sampler) return;
        }

        SDL_GPUGraphicsPipeline *pipeline = pipelines_[blendModeIndex(blend)];
        SDL_BindGPUGraphicsPipeline(pass, pipeline ? pipeline : pipelines_[blendModeIndex(BlendMode::Normal)]);
        const SDL_GPUBufferBinding vertexBuffers[2] = {{quadVertices_, 0}, {instances_.buffer(), 0}};
        SDL_BindGPUVertexBuffers(pass, 0, vertexBuffers, 2);
        const SDL_GPUBufferBinding indexBuffer{quadIndices_, 0};
        SDL_BindGPUIndexBuffer(pass, &indexBuffer, SDL_GPU_INDEXELEMENTSIZE_16BIT);
        if (!samplers.empty()) SDL_BindGPUFragmentSamplers(pass, 0, samplers.data(), Uint32(samplers.size()));

        SDL_DrawGPUIndexedPrimitives(pass, kUnitQuadIndexCount, Uint32(count), 0, 0, Uint32(firstInstance));
    }
}
