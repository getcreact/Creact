#include "render/backend/draw/draw_list.h"

#include "render/backend/draw/box_emitter.h"
#include "render/backend/draw/image_emitter.h"
#include "render/backend/draw/text_input_emitter.h"
#include "render/node_transform.h"

#include <algorithm>
#include <cmath>

namespace creact {
    namespace {
        const std::string &imageAssetOf(const PrimitiveNode &n) {
            const MediaState &media = n.media();

            return media.gif.asset.empty() ? media.imageAsset : media.gif.asset;
        }

        float rasterScaleFor(const Affine2D &m) {
            if (m.isTranslation()) return 1.0f;

            const float s = std::sqrt(std::fabs(m.determinant()));
            if (!(s > 0.0f) || !std::isfinite(s)) return 1.0f;

            const float steps = std::round(std::log2(s) * 4.0f);

            return std::clamp(std::exp2(steps / 4.0f), 0.25f, 8.0f);
        }
    }

    void DrawList::emitText(PrimitiveNode &n, DropShadowPaint dropShadow) {
        const float raster = rasterScaleFor(state_.world);
        if (raster != 1.0f) text_.begin(glyphs_, scale_ * raster, scaleY_ * raster);

        if (n.type == PrimitiveType::TextInput) {
            emitTextInput(n, state_.opacity, state_.offset, text_, buffers_);
        } else {
            text_.emit(
                TextBlock{
                    n.paint.textValue, n.paint, n.paint.textColor, state_.opacity,
                    n.layout.x + n.layout.padL - state_.offset.x, n.layout.y + n.layout.padT - state_.offset.y,
                    std::max(0.0f, n.layout.w - n.layout.padL - n.layout.padR), &n, false, dropShadow
                },
                buffers_);
        }

        if (raster != 1.0f) text_.begin(glyphs_, scale_, scaleY_);
    }

    void DrawList::emitNode(PrimitiveNode &n, DropShadowPaint dropShadow) {
        const float opacity = state_.opacity;
        const DrawOffset offset = state_.offset;
        switch (n.type) {
            case PrimitiveType::Box: emitBox(n, opacity, offset, buffers_, dropShadow); break;
            case PrimitiveType::Text:
                emitBox(n, opacity, offset, buffers_, dropShadow);
                emitText(n, dropShadow);
                break;
            case PrimitiveType::Image:
            case PrimitiveType::Sprite:
            case PrimitiveType::Svg:
                emitBox(n, opacity, offset, buffers_, dropShadow);
                if (void *texture = textureFor(n)) emitReplacedContent(n, texture, dropShadow);

                break;
            case PrimitiveType::NineSlice:
                if (void *texture = textureFor(n)) emitNineSlice(n, texture, opacity, offset, buffers_);

                break;
            case PrimitiveType::TextInput: emitText(n, dropShadow); break;
        }
    }

    void DrawList::emitReplacedContent(const PrimitiveNode &n, void *texture, DropShadowPaint dropShadow) {
        if (dropShadow == DropShadowPaint::PerShape) {
            emitImageDropShadow(n, texture, state_.opacity, state_.offset, buffers_);
        }

        const RoundedRect clip = paddingBoxShape(n, n.layout.x - state_.offset.x, n.layout.y - state_.offset.y);
        if (!clip.rounded()) {
            emitImage(n, texture, state_.opacity, state_.offset, buffers_);

            return;
        }

        buffers_.beginClip(ClipRect{clip.x, clip.y, clip.w, clip.h}, clip.radii);
        emitImage(n, texture, state_.opacity, state_.offset, buffers_);
        buffers_.endClip();
    }

    void *DrawList::textureFor(const PrimitiveNode &n) const {
        const std::string &asset = n.type == PrimitiveType::Svg ? n.media().svg.asset : imageAssetOf(n);
        if (asset.empty() || !resolveTexture_ || !*resolveTexture_) return nullptr;

        return (*resolveTexture_)(asset);
    }
}
