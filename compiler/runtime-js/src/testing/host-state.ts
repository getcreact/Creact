import {discardCommitBatch} from "../reconciler/commit-batch.js";
import {resetTransport} from "../reconciler/host-ops.js";
import {uninstallInputRouter} from "../reconciler/input-router.js";
import {clearNodeRegistry} from "../reconciler/node-registry.js";
import {uninstallStyleReapply} from "../reconciler/reapply.js";
import {stopRootStyles} from "../reconciler/root-style.js";
import {invalidateStyleCache} from "../reconciler/style/invalidation.js";
import {resetVectorTree} from "../reconciler/svg/vector-host.js";
import {resetTopLayer} from "../reconciler/top-layer-root.js";
import {clearTreeDependencies} from "../reconciler/tree-dependents.js";

export default function resetHostState(): void {
  invalidateStyleCache();
  resetTransport();
  discardCommitBatch();
  uninstallInputRouter();
  uninstallStyleReapply();
  stopRootStyles();
  clearNodeRegistry();
  clearTreeDependencies();
  resetVectorTree();
  resetTopLayer();
}
