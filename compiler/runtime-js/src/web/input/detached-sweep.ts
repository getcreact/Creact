import type {WebEngine} from "../engine/engine.js";
import type {CrDomWindow} from "../types.js";
import type {FocusController} from "./focus.js";
import type {PointerTracker} from "./pointer.js";

export class DetachedSweep {
  private seenEngineChanges = -1;

  private frameRequest: number | null = null;

  constructor(
    private readonly engine: WebEngine,
    private readonly window: CrDomWindow,
    private readonly pointer: PointerTracker,
    private readonly focus: FocusController,
  ) {}

  sweep(): void {
    this.pointer.sweepDetached();
    this.focus.dropDetached();
  }

  start(): void {
    const window = this.window;
    if (typeof window.requestAnimationFrame !== "function") return;

    const step = (): void => {
      this.invalidateHoverOnTreeChange();
      this.sweep();
      this.frameRequest = window.requestAnimationFrame(step);
    };
    this.frameRequest = window.requestAnimationFrame(step);
  }

  stop(): void {
    if (this.frameRequest === null) return;

    this.window.cancelAnimationFrame(this.frameRequest);
    this.frameRequest = null;
  }

  private invalidateHoverOnTreeChange(): void {
    const changes = this.engine.changeCount();
    if (changes === this.seenEngineChanges) return;

    this.seenEngineChanges = changes;
    this.pointer.invalidateHover();
  }
}
