import type {CrInstance, CrParent, CrRootContainer} from "./instance-types.js";
import type {CrVariantFlags} from "./style/types.js";

export const UNMATERIALIZED = 0;

const NO_VARIANT_STATE: CrVariantFlags = Object.freeze({});

export function emptyRootContainer(hostHandle: number): CrRootContainer {
  return {
    isRoot: true,
    hostHandle,
    children: [],
    classKey: "",
    variantState: NO_VARIANT_STATE,
    parent: null,
  };
}

export function isHostInstance(parent: CrParent): parent is CrInstance {
  return "kind" in parent;
}

export function isMaterialized(node: CrInstance): boolean {
  return node.hostHandle !== UNMATERIALIZED;
}
