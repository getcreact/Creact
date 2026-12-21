#include "render/backend/gl/glyph_atlas.h"

#include <cstddef>

namespace creact {
    namespace {
        struct PageFormat {
            GLint internalFormat;
            GLenum format;
            GLint filter;
        };

        PageFormat formatOf(AtlasPageKind kind) {
            if (kind == AtlasPageKind::Color) return PageFormat{GL_RGBA8, GL_RGBA, GL_LINEAR};

            return PageFormat{GL_R8, GL_RED, GL_NEAREST};
        }
    }

    void GLGlyphAtlas::forgetTextures() {
        textures_[0] = 0;
        textures_[1] = 0;
        dropGpuStorage();
    }

    bool GLGlyphAtlas::ensureAtlasStorage(AtlasPageKind kind, const AtlasPage &page) {
        GLuint &texture = textures_[size_t(kind)];
        glGenTextures(1, &texture);
        if (!texture) return false;

        const PageFormat format = formatOf(kind);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, format.filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, format.filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format.internalFormat, page.size, page.size, 0, format.format, GL_UNSIGNED_BYTE,
                     nullptr);

        return true;
    }

    bool GLGlyphAtlas::uploadAtlas(const AtlasUpload &upload) {
        const GLuint texture = textures_[size_t(upload.kind)];
        if (!texture || !upload.pixels) return false;

        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, upload.page.size, upload.page.size, formatOf(upload.kind).format,
                        GL_UNSIGNED_BYTE, upload.pixels);

        return true;
    }

    void GLGlyphAtlas::releasePageStorage(AtlasPageKind kind) {
        GLuint &texture = textures_[size_t(kind)];
        if (texture) glDeleteTextures(1, &texture);

        texture = 0;
    }
}
