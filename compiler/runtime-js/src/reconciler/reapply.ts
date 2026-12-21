import {engineOrNull, flushCommands} from "./host-ops.js";
import type {CrInstance} from "./instance-types.js";
import {refreshHostProps} from "./node-props.js";
import {registeredNodes} from "./node-registry.js";
import {classNameHasVariants} from "./style/variants.js";
import {StyleChange} from "./style/types.js";
import {subscribeStyleChanges} from "./style/invalidation.js";
import {trackTreeDependencies} from "./tree-dependents.js";

let unsubscribe: (() => void) | null = null;

function relearnTableFacts(node: CrInstance): void {
  node.hasVariants = classNameHasVariants(node.rawProps.className);
  trackTreeDependencies(node);
}

function restyleMountedNodes(change: StyleChange): void {
  if (!engineOrNull()) return;

  for (const node of registeredNodes()) {
    if (change === StyleChange.Tables) relearnTableFacts(node);

    refreshHostProps(node);
  }

  flushCommands();
}

export function installStyleReapply(): void {
  unsubscribe ??= subscribeStyleChanges(restyleMountedNodes);
}

export function uninstallStyleReapply(): void {
  unsubscribe?.();
  unsubscribe = null;
}
