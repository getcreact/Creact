#include "render/backend/sdlgpu/pipeline_report.h"

#include "assets/asset_names.h"
#include "assets/asset_sources.h"
#include "diagnostics/log.h"
#include "render/backend/sdlgpu/pipeline_instanced.h"

#include <string>

namespace creact {
    namespace {
        constexpr int kCorePipelines = 3;

        std::string missingBlobs(const PipelineStatus &status, const char *ext) {
            const char *const stems[kCorePipelines] = {
                kBoxPipelineDesc.shaderStem, kTextPipelineDesc.shaderStem, kImagePipelineDesc.shaderStem
            };
            const bool ready[kCorePipelines] = {status.box, status.text, status.image};
            std::string missing;
            for (int i = 0; i < kCorePipelines; ++i) {
                if (ready[i]) continue;

                if (!missing.empty()) missing += ", ";

                missing += std::string(stems[i]) + ".vert." + ext + " + " + stems[i] + ".frag." + ext;
            }

            return missing;
        }

        int missingCount(const PipelineStatus &status) {
            return int(!status.box) + int(!status.text) + int(!status.image);
        }

        void reportMissingCore(int missing) {
            CREACT_LOG_ERROR("creact: the SDL3 GPU backend is missing %d of its %d core pipelines, so the renderer "
                             "fails to initialize and the host is not created.",
                             missing, kCorePipelines);
        }

        void reportWhereToLook(const std::string &dir, const char *ext, const std::string &missing) {
            if (!ext) {
                CREACT_LOG_ERROR("creact: cannot pick a shader blob format for this device, so the blobs in "
                                 "\"%s\" cannot be used. Check that the GPU driver matches the SDL3 GPU backend "
                                 "the device was created with.",
                                 dir.c_str());

                return;
            }

            CREACT_LOG_ERROR("creact: searched \"%s\" for %s", dir.c_str(), missing.c_str());
            CREACT_LOG_ERROR(
                "creact: compile creact's shaders (shadercross, or dxc/fxc/glslc per format) and put "
                "the compiled blobs in that directory, i.e. creact_host_create_info::assets_root + \"/shaders\".");
        }
    }

    void reportPipelineStatus(const char *blobExtension, const char *assetsRoot, const PipelineStatus &status) {
        const std::string dir = joinAssetPath(assetsRoot ? assetsRoot : "", asset_names::kShadersDir);
        if (!blobExtension) {
            CREACT_LOG_ERROR("creact: the GPU device reports no shader format creact can load "
                             "(none of SPIR-V, DXIL, MSL, DXBC or metallib).");
        }

        const int missing = blobExtension ? missingCount(status) : kCorePipelines;
        if (missing > 0) {
            reportMissingCore(missing);
            reportWhereToLook(dir, blobExtension, blobExtension ? missingBlobs(status, blobExtension) : std::string());
        }

        if (!status.blur) {
            CREACT_LOG_WARN("creact: no blur pipeline (blur/blit shaders missing from \"%s\"), so text-shadow and "
                            "drop-shadow blur are disabled",
                            dir.c_str());
        }

        if (!status.effects) {
            CREACT_LOG_WARN("creact: no effect pipeline (effect shaders missing from \"%s\"), so filters, clip-path "
                            "and blend modes are skipped",
                            dir.c_str());
        }
    }
}
