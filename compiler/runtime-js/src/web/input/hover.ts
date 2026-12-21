import type {WebEngine} from "../engine/engine.js";
import type {CrWebNode} from "../engine/types.js";
import {NO_BUTTON} from "./event-json.js";
import {ancestryOf, samePath} from "./paths.js";
import type {PointerSender} from "./pointer-sender.js";
import type {CrPointerSample} from "./types.js";

function withoutButton(sample: CrPointerSample): CrPointerSample {
  return sample.button === NO_BUTTON ? sample : {...sample, button: NO_BUTTON};
}

export class HoverTracker {
  private path: CrWebNode[] = [];

  private stale = false;

  constructor(
    private readonly engine: WebEngine,
    private readonly sender: PointerSender,
  ) {}

  hoveredPath(): readonly CrWebNode[] {
    return this.path;
  }

  hoveredLeaf(): CrWebNode | null {
    return this.path[0] ?? null;
  }

  isHovering(): boolean {
    return this.path.length > 0;
  }

  isStale(): boolean {
    return this.stale;
  }

  invalidate(): void {
    this.stale = true;
  }

  markFresh(): void {
    this.stale = false;
  }

  forget(node: CrWebNode): void {
    if (!this.path.includes(node)) return;

    this.path = this.path.filter((hovered) => hovered !== node);
    this.stale = true;
  }

  dropDetached(sample: CrPointerSample): void {
    const detached = this.path.filter((node) => !this.engine.isAttached(node));
    if (detached.length === 0) return;

    this.path = this.path.filter((node) => this.engine.isAttached(node));
    for (const node of detached) this.sender.sendLeave(node, sample);
    this.stale = true;
  }

  moveTo(next: CrWebNode | null, pressSample: CrPointerSample): void {
    const previousPath = this.path;
    const nextPath = ancestryOf(next);
    if (samePath(previousPath, nextPath)) return;

    this.path = nextPath;
    const sample = withoutButton(pressSample);
    const previousLeaf = previousPath[0] ?? null;
    const nextLeaf = nextPath[0] ?? null;
    const leafChanged = previousLeaf !== nextLeaf;
    if (leafChanged) this.sendOverOut(previousLeaf, "pointerOut", nextLeaf, sample);

    for (const node of previousPath) {
      if (!nextPath.includes(node)) this.sender.sendLeave(node, sample);
    }

    if (leafChanged) this.sendOverOut(nextLeaf, "pointerOver", previousLeaf, sample);

    for (const node of [...nextPath].reverse()) {
      if (!previousPath.includes(node) && this.engine.isAlive(node)) this.sender.send(node, "pointerEnter", sample);
    }
  }

  private sendOverOut(node: CrWebNode | null, type: "pointerOver" | "pointerOut", related: CrWebNode | null, sample: CrPointerSample): void {
    if (!node || !this.engine.isAlive(node) || !this.engine.isAttached(node)) return;

    this.sender.send(node, type, sample, {
      path: ancestryOf(node),
      extra: {relatedTarget: related?.handle ?? 0},
    });
  }
}
