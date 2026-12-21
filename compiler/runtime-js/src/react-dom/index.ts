import * as React from "react";
import type {ReactNode, ReactPortal} from "react";
import {isRoot} from "../dom/tree.js";
import {warnOnce} from "../dom/warn.js";
import {instanceFromTarget, nodeFromTarget} from "../reconciler/elements/target.js";
import {resetForm} from "../reconciler/form-reset.js";
import type {CrParent} from "../reconciler/instance-types.js";
import {batchedUpdates, createReconcilerPortal, flushSync} from "../reconciler/root.js";
import {isTopLayerContainer, rootTopLayerContainer, topLayerContainer} from "../reconciler/top-layer.js";
import {version} from "./version.js";

export {batchedUpdates as unstable_batchedUpdates, flushSync} from "../reconciler/root.js";
export {version} from "./version.js";

interface CrDispatcher {
  useHostTransitionStatus(): unknown;
}

const internals = (
  React as unknown as {
    __CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE: {H: CrDispatcher | null};
  }
).__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE;

function dispatcher(): CrDispatcher {
  const current = internals.H;
  if (!current) throw new Error("creact: react-dom hooks can only be called inside a component");

  return current;
}

function portalContainer(container: unknown): CrParent {
  if (container == null) return topLayerContainer();

  const node = nodeFromTarget(container);
  if (!node) {
    warnOnce("createPortal target is not a creact element; rendering into the top layer");

    return topLayerContainer();
  }

  if (isRoot(node) && !isTopLayerContainer(node)) return rootTopLayerContainer(node);

  return node;
}

export function createPortal(children: ReactNode, container?: unknown, key?: unknown): ReactPortal {
  const portalKey = key == null ? null : String(key);

  return createReconcilerPortal(children, portalContainer(container), portalKey) as ReactPortal;
}

export function useFormStatus(): unknown {
  return dispatcher().useHostTransitionStatus();
}

export function useFormState<S, P>(
  action: (state: Awaited<S>, payload: P) => S | Promise<S>,
  initialState: Awaited<S>,
  permalink?: string,
): [state: Awaited<S>, dispatch: (payload: P) => void, isPending: boolean] {
  return React.useActionState(action, initialState, permalink);
}

export function requestFormReset(form: unknown): void {
  const node = instanceFromTarget(form);
  if (!node) {
    throw new Error("Invalid form element. requestFormReset must be passed a form that was rendered by React.");
  }

  resetForm(node);
}

export function preload(_href: string, _options?: unknown): void {}

export function preloadModule(_href: string, _options?: unknown): void {}

export function preinit(_href: string, _options?: unknown): void {}

export function preinitModule(_href: string, _options?: unknown): void {}

export function prefetchDNS(_href: string): void {}

export function preconnect(_href: string, _options?: unknown): void {}

export function findDOMNode(_instance: unknown): never {
  throw new Error("creact: findDOMNode was removed in React 19 and is not supported. Put a ref on the element instead.");
}

export function render(_element: ReactNode, _container?: unknown): never {
  throw new Error("creact: ReactDOM.render was removed in React 19. Use createRoot from 'react-dom/client' (or creact's createRoot).");
}

export function hydrate(_element: ReactNode, _container?: unknown): never {
  throw new Error("creact: ReactDOM.hydrate was removed in React 19. Use hydrateRoot from 'react-dom/client'.");
}

export function unmountComponentAtNode(_container?: unknown): never {
  throw new Error("creact: unmountComponentAtNode was removed in React 19. Call root.unmount() on the root createRoot returned.");
}

export default {
  createPortal,
  flushSync,
  unstable_batchedUpdates: batchedUpdates,
  useFormStatus,
  useFormState,
  requestFormReset,
  preload,
  preloadModule,
  preinit,
  preinitModule,
  prefetchDNS,
  preconnect,
  findDOMNode,
  render,
  hydrate,
  unmountComponentAtNode,
  version,
};
