import type {CrDomEventTarget, CrDomListener} from "../types.js";

export type CrListenOptions = boolean | {capture?: boolean; passive?: boolean};

export class DomListeners {
  private readonly removers: (() => void)[] = [];

  listen(target: CrDomEventTarget, type: string, handler: CrDomListener, options: CrListenOptions = false): void {
    target.addEventListener(type, handler, options);
    this.removers.push(() => target.removeEventListener(type, handler, options));
  }

  removeAll(): void {
    for (const remove of this.removers) remove();
    this.removers.length = 0;
  }
}
