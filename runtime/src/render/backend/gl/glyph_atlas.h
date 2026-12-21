#ifndef CREACT_RENDER_BACKEND_GL_GLYPH_ATLAS_H
#define CREACT_RENDER_BACKEND_GL_GLYPH_ATLAS_H

#include "render/backend/gl/gl_api.h"
#include "render/backend/text/font_atlas.h"

namespace creact {
    class GLGlyphAtlas final : public FontAtlas {
    public:
        GLuint alphaTexture() const { return textures_[size_t(AtlasPageKind::Alpha)]; }

        GLuint colorTexture() const { return textures_[size_t(AtlasPageKind::Color)]; }

        void forgetTextures();

    protected:
        bool ensureAtlasStorage(AtlasPageKind kind, const AtlasPage &page) override;

        bool uploadAtlas(const AtlasUpload &upload) override;

        void releasePageStorage(AtlasPageKind kind) override;

    private:
        GLuint textures_[2] = {};
    };
}

#endif
