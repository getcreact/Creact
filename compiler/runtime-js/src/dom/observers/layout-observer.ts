import type {CrInstance} from "../../reconciler/instance-types.js";
import {nodeOf} from "../element.js";
import type {CrDomNode} from "../tree.js";
import {removeClient} from "./layout-clients.js";
import type {CrLayoutClient} from "./types.js";

export function requireNode(target: unknown, api: string): CrDomNode {
  const node = nodeOf(target);
  if (!node) throw new TypeError(`${api}: the target is not a creact element (pass ref.current)`);

  return node;
}

export function requireCallback(callback: unknown, api: string): void {
  if (typeof callback !== "function") throw new TypeError(`${api}: callback must be a function`);
}

export abstract class CrLayoutObserver<W> implements CrLayoutClient {
  protected readonly watches = new Map<CrDomNode, W>();

  unobserve(target: unknown): void {
    const node = nodeOf(target);
    if (node) this.watches.delete(node);

    if (this.watches.size === 0) removeClient(this);
  }

  disconnect(): void {
    this.watches.clear();
    removeClient(this);
  }

  forget(node: CrInstance): void {
    if (this.watches.delete(node) && this.watches.size === 0) removeClient(this);
  }

  abstract check(): void;
}
