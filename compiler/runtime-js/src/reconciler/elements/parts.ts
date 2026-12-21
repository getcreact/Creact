import {opAppendChild, opDestroy, opInsertBefore, opRemoveChild} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {createElementInstance, materialize, releaseSubtree, updateElementInstance} from "../instances.js";
import {TAG_PROP} from "../style/element-tag.js";
import {elementState} from "./element-record.js";
import type {CrProps} from "./types.js";

type CrPartPrimitive = "box" | "text";

function partsOf(node: CrInstance): Map<string, CrInstance> {
  const state = elementState(node);
  let parts = state.parts as Map<string, CrInstance> | undefined;
  if (!parts) {
    parts = new Map();
    state.parts = parts;
  }

  return parts;
}

export function createTagged(tag: string, primitive: CrPartPrimitive, props: CrProps): CrInstance {
  return createElementInstance(primitive, {...props, [TAG_PROP]: tag});
}

function placePart(owner: CrInstance, part: CrInstance, leading: boolean): void {
  const first = leading ? owner.children[0] : undefined;
  const handle = materialize(part);
  if (first) opInsertBefore(owner.hostHandle, handle, first.hostHandle);
  else opAppendChild(owner.hostHandle, handle);
}

export function syncPart(owner: CrInstance, tag: string, props: CrProps, primitive: CrPartPrimitive = "box", leading = false): void {
  const parts = partsOf(owner);
  const existing = parts.get(tag);
  if (existing) {
    updateElementInstance(existing, {...props, [TAG_PROP]: tag});

    return;
  }

  const part = createTagged(tag, primitive, props);
  part.parent = owner;
  parts.set(tag, part);
  if (owner.hostHandle !== 0) placePart(owner, part, leading);
}

function takeParts(owner: CrInstance): CrInstance[] {
  const parts = elementState(owner).parts as Map<string, CrInstance> | undefined;
  if (!parts) return [];

  const taken = [...parts.values()];
  parts.clear();

  return taken;
}

export function releaseParts(owner: CrInstance): void {
  for (const part of takeParts(owner)) releaseSubtree(part);
}

export function removeParts(owner: CrInstance): void {
  for (const part of takeParts(owner)) {
    opRemoveChild(owner.hostHandle, part.hostHandle);
    opDestroy(part.hostHandle);
    releaseSubtree(part);
  }
}
