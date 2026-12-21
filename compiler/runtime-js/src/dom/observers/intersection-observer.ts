import performanceNow from "../../globals/webidl/clock.js";
import {type CrElement, elementFor} from "../element.js";
import {CrDOMRect, intersectRects, nodeRect} from "../geometry.js";
import {type CrDomNode, isInclusiveAncestor, isLive} from "../tree.js";
import {clips, marginPx, parseMargin, parseThresholds, viewportRect} from "./intersection-geometry.js";
import {addClient} from "./layout-clients.js";
import {CrLayoutObserver, requireCallback, requireNode} from "./layout-observer.js";
import type {CrIntersectionObserverCallback, CrIntersectionObserverEntry, CrIntersectionObserverInit, Margins} from "./types.js";

interface IntersectionWatch {
  readonly node: CrDomNode;
  index: number;
  intersecting: boolean;
}

export class CrIntersectionObserver extends CrLayoutObserver<IntersectionWatch> {
  readonly root: CrElement | null;

  readonly rootMargin: string;

  readonly thresholds: readonly number[];

  private readonly rootNode: CrDomNode | null;

  private readonly margins: Margins;

  constructor(
    private readonly callback: CrIntersectionObserverCallback,
    options: CrIntersectionObserverInit = {},
  ) {
    super();
    requireCallback(callback, "IntersectionObserver");
    this.rootNode = options.root == null ? null : requireNode(options.root, "IntersectionObserver root");
    this.root = this.rootNode ? elementFor(this.rootNode) : null;
    this.margins = parseMargin(options.rootMargin);
    this.rootMargin = this.margins.map(([value, unit]) => `${value}${unit}`).join(" ");
    this.thresholds = parseThresholds(options.threshold ?? 0);
  }

  observe(target: unknown): void {
    const node = requireNode(target, "IntersectionObserver.observe");
    if (!this.watches.has(node)) this.watches.set(node, {node, index: -1, intersecting: false});

    addClient(this);
  }

  takeRecords(): CrIntersectionObserverEntry[] {
    return [];
  }

  private rootBounds(): CrDOMRect | null {
    const base = this.rootNode ? nodeRect(this.rootNode.hostHandle) : viewportRect();
    if (!base) return null;

    const [topMargin, rightMargin, bottomMargin, leftMargin] = this.margins;
    const top = marginPx(topMargin, base.height);
    const right = marginPx(rightMargin, base.width);
    const bottom = marginPx(bottomMargin, base.height);
    const left = marginPx(leftMargin, base.width);

    return new CrDOMRect(base.x - left, base.y - top, base.width + left + right, base.height + top + bottom);
  }

  private clipped(node: CrDomNode, rect: CrDOMRect): CrDOMRect | null {
    let out: CrDOMRect | null = rect;
    for (let ancestor = node.parent; ancestor && out && ancestor !== this.rootNode; ancestor = ancestor.parent) {
      if (!clips(ancestor)) continue;

      const clip = nodeRect(ancestor.hostHandle);
      if (clip) out = intersectRects(out, clip);
    }

    return out;
  }

  private visibleRect(node: CrDomNode, rect: CrDOMRect, bounds: CrDOMRect | null): CrDOMRect | null {
    if (!bounds) return null;

    if (this.rootNode && !isInclusiveAncestor(this.rootNode, node)) return null;

    const inside = this.clipped(node, rect);

    return inside ? intersectRects(inside, bounds) : null;
  }

  check(): void {
    const bounds = this.rootBounds();
    const time = performanceNow();
    const entries: CrIntersectionObserverEntry[] = [];
    for (const watch of this.watches.values()) {
      if (!isLive(watch.node)) continue;

      const rect = nodeRect(watch.node.hostHandle);
      if (!rect) continue;

      const hit = this.visibleRect(watch.node, rect, bounds);
      const area = rect.width * rect.height;
      const ratio = hit ? (area > 0 ? (hit.width * hit.height) / area : 1) : 0;
      const intersecting = hit !== null;
      let index = 0;
      for (const t of this.thresholds) if (t === 0 ? intersecting : ratio >= t) index++;

      if (watch.index === index && watch.intersecting === intersecting) continue;

      watch.index = index;
      watch.intersecting = intersecting;
      entries.push({
        time,
        target: elementFor(watch.node),
        rootBounds: bounds,
        boundingClientRect: rect,
        intersectionRect: hit ?? new CrDOMRect(),
        intersectionRatio: ratio,
        isIntersecting: intersecting,
      });
    }

    if (entries.length > 0) this.callback(entries, this);
  }
}
