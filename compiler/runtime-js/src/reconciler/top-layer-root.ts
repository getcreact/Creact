import type {CrInstance, CrParent, CrRootContainer, CrTopLayerHooks} from "./instance-types.js";
import {isHostInstance} from "./node.js";

let current: CrRootContainer | null = null;

let hooks: CrTopLayerHooks | null = null;

export function currentRoot(): CrRootContainer | null {
  return current;
}

export function enterRoot(container: CrParent): void {
  if (isHostInstance(container) || container === current) return;

  if (hooks?.isLayerContainer(container)) return;

  current = container;
  hooks?.rootEntered(container);
}

export function releaseTopLayerRoot(released: CrRootContainer): void {
  if (current === released) current = null;

  hooks?.rootReleased(released);
}

export function setTopLayerHooks(next: CrTopLayerHooks): void {
  hooks = next;
}

export function insertedIntoParent(parent: CrParent, child: CrInstance): void {
  hooks?.inserted(parent, child);
}

export function resetTopLayer(): void {
  current = null;
  hooks?.reset();
}
