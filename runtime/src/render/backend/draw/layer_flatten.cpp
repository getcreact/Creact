#include "render/backend/draw/layer_flatten.h"

#include <vector>

namespace creact {
    namespace {
        using Group = LayerGroups::Group;

        bool layerFree(DrawKind kind) {
            return kind == DrawKind::Box || kind == DrawKind::Text || kind == DrawKind::Image;
        }

        size_t instancesSince(const DrawBuffers &buffers, const Group &g) {
            return (buffers.boxes().size() - g.boxes) + (buffers.texts().size() - g.texts) +
                   (buffers.images().size() - g.images);
        }

        void scaleColor(float &r, float &g, float &b, float &a, float k) {
            r *= k;
            g *= k;
            b *= k;
            a *= k;
        }

        void scaleColor4(float (&c)[4], float k) {
            scaleColor(c[0], c[1], c[2], c[3], k);
        }

        void multiplyBoxes(std::vector<BoxInstance> &boxes, size_t from, float k) {
            for (size_t i = from; i < boxes.size(); ++i) {
                BoxInstance &b = boxes[i];
                scaleColor(b.fillR, b.fillG, b.fillB, b.fillA, k);
                scaleColor(b.bordR, b.bordG, b.bordB, b.bordA, k);
                scaleColor4(b.gradColor0, k);
                scaleColor4(b.gradColor1, k);
                scaleColor4(b.gradColor2, k);
                scaleColor4(b.gradColor3, k);
            }
        }

        void multiplyGradientTables(DrawBuffers &buffers, const Group &g, float k) {
            std::vector<GradientUniforms> &gradients = buffers.mutableGradients();
            const std::vector<DrawCmd> &cmds = buffers.commands();
            for (size_t i = g.cmd + 1; i < cmds.size(); ++i) {
                const int index = cmds[i].gradient;
                if (index < 0 || size_t(index) >= gradients.size()) continue;

                for (float (&c)[4]: gradients[size_t(index)].colors) scaleColor4(c, k);
            }
        }

        template<typename Instance>
        void multiplyTinted(std::vector<Instance> &list, size_t from, float k) {
            for (size_t i = from; i < list.size(); ++i) scaleColor(list[i].r, list[i].g, list[i].b, list[i].a, k);
        }
    }

    bool flattenable(const DrawBuffers &buffers, const Group &g) {
        if (g.effect) return false;

        const std::vector<DrawCmd> &cmds = buffers.commands();
        bool onlyText = true;
        for (size_t i = g.cmd + 1; i < cmds.size(); ++i) {
            if (!layerFree(cmds[i].kind)) return false;

            onlyText = onlyText && cmds[i].kind == DrawKind::Text;
        }

        return onlyText || instancesSince(buffers, g) <= 1;
    }

    void multiplyGroup(DrawBuffers &buffers, const Group &g, float opacity) {
        multiplyBoxes(buffers.mutableBoxes(), g.boxes, opacity);
        multiplyGradientTables(buffers, g, opacity);
        multiplyTinted(buffers.mutableTexts(), g.texts, opacity);
        multiplyTinted(buffers.mutableImages(), g.images, opacity);
    }
}
