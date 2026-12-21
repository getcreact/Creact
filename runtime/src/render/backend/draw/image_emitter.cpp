#include "render/backend/draw/image_emitter.h"

#include "render/backend/draw/node_geometry.h"
#include "render/backend/draw/opacity.h"
#include "render/backend/draw/shadow_blur.h"

#include <algorithm>
#include <optional>

namespace creact {
    namespace {
        Color tintOf(const PrimitiveNode &n) {
            const bool tintIsCurrentColor = has(n.paint.currentColorMask,
                                                PrimitiveNode::Paint::CurrentColor::ImageTint);

            return tintIsCurrentColor ? n.paint.textColor : n.media().imageTint;
        }

        BlendMode imageBlend(const PrimitiveNode::Paint &p) {
            return fixedFunctionBlend(p.blendMode) ? p.blendMode : BlendMode::Normal;
        }

        DrawRect sourceUV(const MediaState &p) {
            return DrawRect{p.uvX, p.uvY, p.uvW != 0.0f ? p.uvW : 1.0f, p.uvH != 0.0f ? p.uvH : 1.0f};
        }

        ImageInstance imageInstance(const DrawRect &dst, const DrawRect &uv, const Color &premultipliedTint) {
            ImageInstance ii{};
            ii.x = dst.x;
            ii.y = dst.y;
            ii.w = dst.w;
            ii.h = dst.h;
            ii.uvX = uv.x;
            ii.uvY = uv.y;
            ii.uvW = uv.w;
            ii.uvH = uv.h;
            ii.r = premultipliedTint.r;
            ii.g = premultipliedTint.g;
            ii.b = premultipliedTint.b;
            ii.a = premultipliedTint.a;

            return ii;
        }

        struct Placement {
            DrawRect dst;
            DrawRect uv;
        };

        DrawRect contentRect(const PrimitiveNode &n, DrawOffset offset) {
            const DrawRect box = nodeRect(n, offset);
            const PrimitiveNode::Layout &l = n.layout;

            return DrawRect{
                box.x + l.padL, box.y + l.padT, std::max(0.0f, box.w - l.padL - l.padR),
                std::max(0.0f, box.h - l.padT - l.padB)
            };
        }

        std::optional<Placement> placeImage(const PrimitiveNode &n, DrawOffset offset) {
            const DrawRect content = contentRect(n, offset);
            const DrawRect uv = sourceUV(n.media());
            const PaintEffects &fx = n.paint.fx;
            const float naturalW = n.media().image.width;
            const float naturalH = n.media().image.height;
            if (n.type == PrimitiveType::Svg || fx.objectFit == ObjectFit::Fill || !(naturalW > 0.0f) ||
                !(naturalH > 0.0f)) {
                return Placement{content, uv};
            }

            const FittedRect f = fitObject(fx.objectFit, fx.objectX, fx.objectY, content.w, content.h, naturalW,
                                           naturalH);
            if (!(f.w > 0.0f) || !(f.h > 0.0f)) return std::nullopt;

            const float x0 = std::max(f.x, 0.0f), y0 = std::max(f.y, 0.0f);
            const float x1 = std::min(f.x + f.w, content.w), y1 = std::min(f.y + f.h, content.h);
            if (!(x1 > x0 && y1 > y0)) return std::nullopt;

            return Placement{
                DrawRect{content.x + x0, content.y + y0, x1 - x0, y1 - y0},
                DrawRect{
                    uv.x + uv.w * (x0 - f.x) / f.w, uv.y + uv.h * (y0 - f.y) / f.h, uv.w * (x1 - x0) / f.w,
                    uv.h * (y1 - y0) / f.h
                }
            };
        }

        void emitDropShadow(const PrimitiveNode &n, const Placement &place, void *texture, float opacity,
                            DrawBuffers &out) {
            const ShadowSpec &sh = n.paint.decor().filterDropShadow;
            if (!sh.present) return;

            const float blur = clampShadowBlur(sh.blur, kMaxShadowBlur);
            const bool offscreen = blursOffscreen(blur);
            DrawRect dst = place.dst;
            dst.x += sh.offsetX;
            dst.y += sh.offsetY;
            out.addImage(imageInstance(dst, place.uv, premultipliedShadow(sh, opacity)),
                         offscreen ? DrawKind::ImageShadow : DrawKind::Image, texture, offscreen ? blur : 0.0f);
        }

        struct SliceInsets {
            float top, right, bottom, left;
        };

        SliceInsets fittedInsets(const MediaState &p, float w, float h) {
            SliceInsets s{
                std::max(0.0f, p.sliceTop), std::max(0.0f, p.sliceRight), std::max(0.0f, p.sliceBottom),
                std::max(0.0f, p.sliceLeft)
            };
            if (s.left + s.right > w) {
                const float k = (s.left + s.right) > 0.0f ? w / (s.left + s.right) : 0.0f;
                s.left *= k;
                s.right *= k;
            }

            if (s.top + s.bottom > h) {
                const float k = (s.top + s.bottom) > 0.0f ? h / (s.top + s.bottom) : 0.0f;
                s.top *= k;
                s.bottom *= k;
            }

            return s;
        }

        SliceInsets uvInsets(const MediaState &p, const DrawRect &uv, float fallbackW, float fallbackH) {
            const float srcW = p.assetW > 0.0f ? p.assetW : fallbackW;
            const float srcH = p.assetH > 0.0f ? p.assetH : fallbackH;
            const float fx = srcW > 0.0f ? uv.w / srcW : 0.0f;
            const float fy = srcH > 0.0f ? uv.h / srcH : 0.0f;

            return SliceInsets{p.sliceTop * fy, p.sliceRight * fx, p.sliceBottom * fy, p.sliceLeft * fx};
        }

        struct Bands {
            float start[3];
            float size[3];
        };

        Bands bands(float origin, float extent, float lead, float trail) {
            const float middle = std::max(0.0f, extent - lead - trail);

            return Bands{{origin, origin + lead, origin + lead + middle}, {lead, middle, trail}};
        }
    }

    void emitImageDropShadow(const PrimitiveNode &n, void *texture, float opacity, DrawOffset offset,
                             DrawBuffers &out) {
        const std::optional<Placement> place = placeImage(n, offset);
        if (place) emitDropShadow(n, *place, texture, opacity, out);
    }

    void emitImage(const PrimitiveNode &n, void *texture, float opacity, DrawOffset offset, DrawBuffers &out) {
        const std::optional<Placement> place = placeImage(n, offset);
        if (!place) return;

        out.addImage(imageInstance(place->dst, place->uv, premultiplied(tintOf(n), opacity)), DrawKind::Image, texture,
                     0.0f, imageBlend(n.paint));
    }

    void emitNineSlice(const PrimitiveNode &n, void *texture, float opacity, DrawOffset offset, DrawBuffers &out) {
        const DrawRect dst = nodeRect(n, offset);
        const DrawRect uv = sourceUV(n.media());
        const SliceInsets inset = fittedInsets(n.media(), dst.w, dst.h);
        const SliceInsets uvInset = uvInsets(n.media(), uv, dst.w, dst.h);
        const Bands cols = bands(dst.x, dst.w, inset.left, inset.right);
        const Bands rows = bands(dst.y, dst.h, inset.top, inset.bottom);
        const Bands uvCols = bands(uv.x, uv.w, uvInset.left, uvInset.right);
        const Bands uvRows = bands(uv.y, uv.h, uvInset.top, uvInset.bottom);
        const Color tint = premultiplied(tintOf(n), opacity);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                const DrawRect patch{cols.start[col], rows.start[row], cols.size[col], rows.size[row]};
                if (patch.w <= 0.0f || patch.h <= 0.0f) continue;

                const DrawRect patchUV{uvCols.start[col], uvRows.start[row], uvCols.size[col], uvRows.size[row]};
                out.addImage(imageInstance(patch, patchUV, tint), DrawKind::Image, texture, 0.0f, imageBlend(n.paint));
            }
        }
    }
}
