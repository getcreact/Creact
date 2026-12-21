import type {ReactNode} from "react";
import type {CrAnyBridge} from "../bridge/types.js";
import {type CrReactErrorInfo, createRoot as createCrRoot} from "../reconciler/root.js";

export {version} from "./version.js";

export interface CrDomRootOptions {
  bridge?: CrAnyBridge;
  identifierPrefix?: string;
  onUncaughtError?: (error: unknown, info?: CrReactErrorInfo) => void;
  onCaughtError?: (error: unknown, info?: CrReactErrorInfo) => void;
  onRecoverableError?: (error: unknown, info?: CrReactErrorInfo) => void;
}

export interface CrDomRoot {
  render(children: ReactNode): void;
  unmount(): void;
}

export function createRoot(_container?: unknown, options: CrDomRootOptions = {}): CrDomRoot {
  return createCrRoot(options);
}

export function hydrateRoot(container: unknown, initialChildren: ReactNode, options: CrDomRootOptions = {}): CrDomRoot {
  const root = createRoot(container, options);
  root.render(initialChildren);

  return root;
}

export default {createRoot, hydrateRoot};
