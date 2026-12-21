import {installElementLayer} from "../../dom/element-layer.js";
import {isInclusiveAncestor} from "../../dom/tree.js";
import {InputVerdict} from "../event-types.js";
import {isDefaultPrevented, isStopped} from "../input-verdict.js";
import type {CrInstance} from "../instance-types.js";
import {nodeForHandle} from "../node-registry.js";
import {elementTag} from "./element-record.js";
import {isPortalTop, reactParentOf, reactPathFrom} from "./element-tree.js";
import {behaviorsFor} from "./registry.js";
import type {CrRoutedEvent} from "./types.js";

type CrInvokeHandlers = (handle: number, event: CrRoutedEvent) => number;

interface CrDefaultActionDispatch {
  readonly type: string;
  readonly leaf: CrInstance;
  last: CrInstance;
  prevented: boolean;
}

let activeDispatch: CrDefaultActionDispatch | null = null;

function dispatchReaching(node: CrInstance, type: string): CrDefaultActionDispatch {
  const active = activeDispatch;
  if (active !== null && active.type === type && isInclusiveAncestor(node, active.last.parent)) return active;

  return {type, leaf: node, last: node, prevented: false};
}

function trackDispatch(node: CrInstance, type: string, prevented: boolean): boolean {
  const dispatch = dispatchReaching(node, type);
  activeDispatch = dispatch;
  dispatch.last = node;
  dispatch.prevented ||= prevented;

  return dispatch.prevented;
}

function runDefaults(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  let consumed = false;
  for (const behavior of behaviorsFor(elementTag(node))) {
    if (!behavior.event) continue;

    try {
      consumed = behavior.event(node, event, prevented || consumed) === true || consumed;
    } catch (err) {
      console.error("creact: element default action threw", err);
    }
  }

  return consumed;
}

export function afterElementHandlers(handle: number, event: CrRoutedEvent, verdict: number, invoke: CrInvokeHandlers): number {
  const node = nodeForHandle(handle);
  if (!node) return verdict;

  let prevented = trackDispatch(node, event.type, isDefaultPrevented(verdict));
  if (runDefaults(node, event, prevented)) {
    prevented = trackDispatch(node, event.type, true);
    verdict |= InputVerdict.DefaultPrevented;
  }

  if (isStopped(verdict) || !isPortalTop(node)) return verdict;

  for (let ancestor = reactParentOf(node); ancestor; ancestor = reactParentOf(ancestor)) {
    const ancestorVerdict = invoke(ancestor.hostHandle, {...event});
    prevented ||= isDefaultPrevented(ancestorVerdict);
    prevented = runDefaults(ancestor, event, prevented) || prevented;
    if (isStopped(ancestorVerdict)) break;
  }

  activeDispatch = null;

  return verdict | InputVerdict.Stopped | (prevented ? InputVerdict.DefaultPrevented : 0);
}

export function runDefaultActions(path: readonly CrInstance[], event: CrRoutedEvent, prevented: boolean): boolean {
  const leaf = path[0];
  if (leaf === undefined) return false;

  const dispatch: CrDefaultActionDispatch = {type: event.type, leaf, last: leaf, prevented};
  activeDispatch = dispatch;
  let consumed = false;
  try {
    for (const node of path) {
      dispatch.last = node;
      if (runDefaults(node, event, prevented || consumed)) consumed = true;
    }
  } finally {
    activeDispatch = null;
  }

  return consumed;
}

export function currentDispatchTarget(): CrInstance | null {
  return activeDispatch?.leaf ?? null;
}

installElementLayer({
  defaultActions(node, type, prevented) {
    runDefaultActions(reactPathFrom(node), {type, defaultPrevented: prevented}, prevented);
  },
});
