import {deviceScaleOf, getViewport} from "../../reconciler/style/viewport.js";
import {elementFor} from "../element.js";
import {CrDOMRect, layoutBoxOf} from "../geometry.js";
import {type CrDomNode, isLive} from "../tree.js";
import {addClient} from "./layout-clients.js";
import {CrLayoutObserver, requireCallback, requireNode} from "./layout-observer.js";
import type {CrResizeObserverCallback, CrResizeObserverEntry} from "./types.js";

type CrResizeObserverBox = "content-box" | "border-box" | "device-pixel-content-box";

interface ResizeWatch {
  readonly node: CrDomNode;
  box: CrResizeObserverBox;
  lastW: number;
  lastH: number;
}

function isResizeBox(box: string): box is CrResizeObserverBox {
  return box === "content-box" || box === "border-box" || box === "device-pixel-content-box";
}

export class CrResizeObserver extends CrLayoutObserver<ResizeWatch> {
  constructor(private readonly callback: CrResizeObserverCallback) {
    super();
    requireCallback(callback, "ResizeObserver");
  }

  observe(target: unknown, options?: {box?: string}): void {
    const node = requireNode(target, "ResizeObserver.observe");
    const box = options?.box ?? "content-box";
    if (!isResizeBox(box)) throw new TypeError(`ResizeObserver.observe: '${box}' is not a valid box`);

    const watch = this.watches.get(node);
    if (!watch) this.watches.set(node, {node, box, lastW: Number.NaN, lastH: Number.NaN});
    else if (watch.box !== box) {
      watch.box = box;
      watch.lastW = Number.NaN;
      watch.lastH = Number.NaN;
    }

    addClient(this);
  }

  check(): void {
    const entries: CrResizeObserverEntry[] = [];
    const scale = deviceScaleOf(getViewport());
    for (const watch of this.watches.values()) {
      if (!isLive(watch.node)) continue;

      const box = layoutBoxOf(watch.node.hostHandle);
      if (!box) continue;

      const contentW = Math.max(0, box.w - box.bl - box.br - box.pl - box.pr);
      const contentH = Math.max(0, box.h - box.bt - box.bb - box.pt - box.pb);
      const deviceW = Math.round(contentW * scale);
      const deviceH = Math.round(contentH * scale);
      const width = watch.box === "border-box" ? box.w : watch.box === "content-box" ? contentW : deviceW;
      const height = watch.box === "border-box" ? box.h : watch.box === "content-box" ? contentH : deviceH;
      if (watch.lastW === width && watch.lastH === height) continue;

      watch.lastW = width;
      watch.lastH = height;
      entries.push({
        target: elementFor(watch.node),
        contentRect: new CrDOMRect(box.pl, box.pt, contentW, contentH),
        borderBoxSize: [{inlineSize: box.w, blockSize: box.h}],
        contentBoxSize: [{inlineSize: contentW, blockSize: contentH}],
        devicePixelContentBoxSize: [{inlineSize: deviceW, blockSize: deviceH}],
      });
    }

    if (entries.length > 0) this.callback(entries, this);
  }
}
