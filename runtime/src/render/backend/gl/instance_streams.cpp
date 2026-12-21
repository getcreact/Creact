#include "render/backend/gl/instance_streams.h"

#include "render/backend/unit_quad.h"

namespace creact {
    namespace {
        constexpr GLuint kCornerLocation = 0;
        constexpr GLuint kFirstInstanceLocation = 1;

        template<typename Instance>
        void streamInto(GLuint buffer, const std::vector<Instance> &instances) {
            glBindBuffer(GL_ARRAY_BUFFER, buffer);
            glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(instances.size() * sizeof(Instance)),
                         instances.empty() ? nullptr : instances.data(), GL_STREAM_DRAW);
        }

        void bindTexture(GLuint texture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
        }

        void bindGlyphTextures(GlyphTextures atlas) {
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, atlas.color ? atlas.color : atlas.alpha);
            bindTexture(atlas.alpha);
        }
    }

    bool GLInstanceStreams::create() {
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &quadVertices_);
        glGenBuffers(1, &quadIndices_);
        glGenBuffers(kRingSize, boxes_.buffers);
        glGenBuffers(kRingSize, texts_.buffers);
        glGenBuffers(kRingSize, images_.buffers);
        if (!vao_ || !quadVertices_ || !quadIndices_ || !boxes_.at(0) || !texts_.at(0) || !images_.at(0)) return false;

        glBindVertexArray(vao_);
        enabledAttributes_ = 0;
        glBindBuffer(GL_ARRAY_BUFFER, quadVertices_);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kUnitQuadVertices), kUnitQuadVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(kCornerLocation);
        glVertexAttribPointer(kCornerLocation, 2, GL_FLOAT, GL_FALSE, sizeof(UnitQuadVertex), nullptr);
        glVertexAttribDivisor(kCornerLocation, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIndices_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kUnitQuadIndices), kUnitQuadIndices, GL_STATIC_DRAW);

        return true;
    }

    void GLInstanceStreams::release() {
        if (quadVertices_) glDeleteBuffers(1, &quadVertices_);

        if (quadIndices_) glDeleteBuffers(1, &quadIndices_);

        for (Ring *ring: {&boxes_, &texts_, &images_}) {
            if (ring->at(0)) glDeleteBuffers(kRingSize, ring->buffers);

            *ring = Ring{};
        }

        if (vao_) glDeleteVertexArrays(1, &vao_);

        vao_ = 0;
        quadVertices_ = 0;
        quadIndices_ = 0;
        current_ = 0;
        enabledAttributes_ = 0;
    }

    void GLInstanceStreams::upload(const DrawList &list, const std::vector<TextInstance> &texts) {
        current_ = (current_ + 1) % kRingSize;
        streamInto(boxes_.at(current_), list.boxes());
        streamInto(texts_.at(current_), texts);
        streamInto(images_.at(current_), list.images());
    }

    void GLInstanceStreams::bind() const {
        glBindVertexArray(vao_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIndices_);
    }

    void GLInstanceStreams::setInstanceAttributes(uint32_t count, GLsizei stride, size_t base) {
        for (uint32_t i = 0; i < count; ++i) {
            const GLuint location = kFirstInstanceLocation + i;
            const uint32_t bit = 1u << location;
            if (!(enabledAttributes_ & bit)) {
                glEnableVertexAttribArray(location);
                glVertexAttribDivisor(location, 1);
                enabledAttributes_ |= bit;
            }

            glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, stride,
                                  reinterpret_cast<const void *>(base + attributeOffset(i)));
        }
    }

    void GLInstanceStreams::draw(size_t count) {
        glDrawElementsInstanced(GL_TRIANGLES, kUnitQuadIndexCount, GL_UNSIGNED_SHORT, nullptr, GLsizei(count));
    }

    void GLInstanceStreams::useProgram(const GLProgram &program, GLViewport viewport) const {
        program.use(viewport.w, viewport.h, viewport.x, viewport.y);
        program.setClip(clip_ ? *clip_ : ClipUniforms{});
    }

    void GLInstanceStreams::drawBoxes(const GLProgram &program, size_t first, size_t count, GLViewport viewport,
                                      const GradientUniforms *gradient) {
        if (!count || !program.id) return;

        useProgram(program, viewport);
        if (gradient) program.setGradient(*gradient);
        glBindBuffer(GL_ARRAY_BUFFER, boxes_.at(current_));
        setInstanceAttributes(instanceAttributeCount<BoxInstance>(), sizeof(BoxInstance), first * sizeof(BoxInstance));
        draw(count);
    }

    void GLInstanceStreams::drawTexts(const GLProgram &program, GlyphTextures atlas, size_t first, size_t count,
                                      GLViewport viewport) {
        if (!count || !program.id || !atlas.alpha) return;

        useProgram(program, viewport);
        bindGlyphTextures(atlas);
        glBindBuffer(GL_ARRAY_BUFFER, texts_.at(current_));
        setInstanceAttributes(instanceAttributeCount<TextInstance>(), sizeof(TextInstance),
                              first * sizeof(TextInstance));
        draw(count);
    }

    void GLInstanceStreams::drawImages(const GLProgram &program, GLuint texture, size_t first, size_t count,
                                       GLViewport viewport) {
        if (!count || !program.id || !texture) return;

        useProgram(program, viewport);
        bindTexture(texture);
        glBindBuffer(GL_ARRAY_BUFFER, images_.at(current_));
        setInstanceAttributes(instanceAttributeCount<ImageInstance>(), sizeof(ImageInstance),
                              first * sizeof(ImageInstance));
        draw(count);
    }
}
