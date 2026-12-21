import {opAppendChild, opDestroy, opInsertBefore, opRemoveChild} from "./host-ops.js";
import type {CrInstance, CrParent} from "./instance-types.js";
import {materialize, releaseSubtree} from "./instances.js";
import {isAbsorbedBy, textOwnerOf} from "./nested-text.js";
import {isMaterialized} from "./node.js";
import {refreshHostProps, refreshTextOwner} from "./node-props.js";
import {releaseFocusInside} from "./pseudo-state.js";
import {noteChildrenChanged} from "./tree-dependents.js";

function detachFromList(parent: CrParent, child: CrInstance): void {
  const at = parent.children.indexOf(child);
  if (at >= 0) parent.children.splice(at, 1);
}

function placeInList(parent: CrParent, child: CrInstance, before: CrInstance | null): void {
  detachFromList(parent, child);
  const at = before ? parent.children.indexOf(before) : -1;
  if (at >= 0) parent.children.splice(at, 0, child);
  else parent.children.push(child);

  child.parent = parent;
}

export function appendInitialChild(parent: CrInstance, child: CrInstance): void {
  placeInList(parent, child, null);
}

function placeAbsorbed(child: CrInstance): void {
  const owner = textOwnerOf(child);
  if (owner && isMaterialized(owner) && child.kind === "element") materialize(child);

  refreshTextOwner(child);
}

export function appendChild(parent: CrParent, child: CrInstance): void {
  placeInList(parent, child, null);
  if (isAbsorbedBy(parent)) placeAbsorbed(child);
  else opAppendChild(parent.hostHandle, materialize(child));

  noteChildrenChanged(parent);
}

export function insertBefore(parent: CrParent, child: CrInstance, before: CrInstance): void {
  placeInList(parent, child, before);
  if (isAbsorbedBy(parent)) placeAbsorbed(child);
  else opInsertBefore(parent.hostHandle, materialize(child), before.hostHandle);

  noteChildrenChanged(parent);
}

function removeAbsorbedChild(parent: CrParent, child: CrInstance): void {
  const owner = textOwnerOf(child);
  detachFromList(parent, child);
  child.parent = null;
  if (isMaterialized(child)) opDestroy(child.hostHandle);
  releaseSubtree(child);
  if (owner) refreshHostProps(owner);
}

export function removeChild(parent: CrParent, child: CrInstance): void {
  if (isAbsorbedBy(parent)) {
    removeAbsorbedChild(parent, child);

    return;
  }

  releaseFocusInside(child);
  detachFromList(parent, child);
  child.parent = null;
  opRemoveChild(parent.hostHandle, child.hostHandle);
  opDestroy(child.hostHandle);
  releaseSubtree(child);
  noteChildrenChanged(parent);
}

export function removeAllChildren(parent: CrParent): void {
  for (const child of [...parent.children]) removeChild(parent, child);
}
