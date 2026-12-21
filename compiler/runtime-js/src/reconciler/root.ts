import "./elements/base.js";
import "./on-demand/handlers.js";
import "./on-demand/forms.js";
import "./on-demand/controls.js";
import "./on-demand/select.js";
import "./on-demand/meters.js";
import "./on-demand/links.js";
import "./on-demand/labels.js";
import "./on-demand/dialog.js";
import "./on-demand/details.js";
import "./on-demand/tooltips.js";
import "./on-demand/dom.js";
import "./on-demand/mediaqueries.js";
import "./on-demand/selectors.js";
import "./on-demand/systemvalues.js";
import "./on-demand/rootstyles.js";
import "./on-demand/svg.js";
import {createElement, type ReactNode} from "react";
import Reconciler from "react-reconciler";
import {ConcurrentRoot} from "react-reconciler/constants.js";
import {BridgeProvider} from "../bridge/hooks.js";
import {LocalBridge} from "../bridge/local-bridge.js";
import type {CrAnyBridge, CrRuntimeCommand} from "../bridge/types.js";
import {hostConfig} from "./host-config.js";
import {flushCommands, opCreate, opDestroy, opSetRoot} from "./host-ops.js";
import type {CrRootContainer} from "./instance-types.js";
import {emptyRootContainer} from "./node.js";
import {ROOT_BOX_PROPS, trackRootContainer, untrackRootContainer} from "./root-style.js";
import {withDevOverlay} from "./style/dev-overlay.js";
import {setHostTransitionStarter} from "./form-transition.js";
import {setSyncWorkFlusher} from "./sync-work.js";
import {releaseTopLayerRoot} from "./top-layer-root.js";

declare const process: {env: {NODE_ENV?: string}};

export interface CrReactErrorInfo {
  componentStack?: string;
}

type CrErrorHandler = (error: unknown, info?: CrReactErrorInfo) => void;

type CrFiberRoot = {readonly __crFiberRoot: true};

interface CrReconciler {
  createContainer(
    container: CrRootContainer,
    tag: number,
    hydrationCallbacks: null,
    isStrictMode: boolean,
    concurrentUpdatesByDefault: null,
    identifierPrefix: string,
    onUncaughtError: CrErrorHandler,
    onCaughtError: CrErrorHandler,
    onRecoverableError: CrErrorHandler,
    onDefaultTransitionIndicator: () => void,
  ): CrFiberRoot;

  updateContainer(element: ReactNode, root: CrFiberRoot, parent: null, callback: null): number;

  updateContainerSync(element: ReactNode, root: CrFiberRoot, parent: null, callback: null): number;

  flushSyncWork(): void;

  flushPassiveEffects(): boolean;

  flushSyncFromReconciler<R>(callback?: () => R): R;

  batchedUpdates<A, R>(callback: (argument: A) => R, argument: A): R;

  createPortal(children: ReactNode, container: unknown, implementation: null, key: string | null): ReactNode;

  startHostTransition(formFiber: unknown, pendingState: unknown, action: unknown, formData: unknown): void;
}

interface CrRootErrorHandlers {
  onUncaughtError: CrErrorHandler;
  onCaughtError: CrErrorHandler;
  onRecoverableError: CrErrorHandler;
}

export interface CrRoot {
  render(element: ReactNode): void;

  unmount(): void;
}

export interface CrCreateRootOptions {
  bridge?: CrAnyBridge;
  identifierPrefix?: string;
  onUncaughtError?: CrErrorHandler;
  onCaughtError?: CrErrorHandler;
  onRecoverableError?: CrErrorHandler;
}

const IDENTIFIER_PREFIX = "creact";

const reconcilerFactory = ((Reconciler as unknown as {default?: typeof Reconciler}).default ?? Reconciler) as unknown as (config: typeof hostConfig) => CrReconciler;

const reconciler = reconcilerFactory(hostConfig);

setSyncWorkFlusher(() => reconciler.flushSyncWork());

setHostTransitionStarter((fiber, pending, action, formData) => reconciler.startHostTransition(fiber, pending, action, formData));

export function flushSync<R>(callback?: () => R): R {
  return reconciler.flushSyncFromReconciler(callback);
}

export function batchedUpdates<A, R>(callback: (argument: A) => R, argument: A): R {
  return reconciler.batchedUpdates(callback, argument);
}

export function createReconcilerPortal(children: ReactNode, container: unknown, key: string | null): ReactNode {
  return reconciler.createPortal(children, container, null, key);
}

function createFiberRoot(container: CrRootContainer, identifierPrefix: string, handlers: CrRootErrorHandlers): CrFiberRoot {
  const hydrationCallbacks = null;
  const isStrictMode = false;
  const concurrentUpdatesByDefault = null;
  const onDefaultTransitionIndicator = (): void => {};

  return reconciler.createContainer(
    container,
    ConcurrentRoot,
    hydrationCallbacks,
    isStrictMode,
    concurrentUpdatesByDefault,
    identifierPrefix,
    handlers.onUncaughtError,
    handlers.onCaughtError,
    handlers.onRecoverableError,
    onDefaultTransitionIndicator,
  );
}

function describeError(error: unknown): {message: string; stack: string} {
  if (error instanceof Error) return {message: error.message || String(error), stack: error.stack ?? ""};

  return {message: String(error), stack: ""};
}

function logReactError(error: unknown, info?: CrReactErrorInfo): void {
  const {message, stack} = describeError(error);
  console.error("creact: react error", message, stack, info?.componentStack ?? "");
}

function reportFatalError(bridge: CrAnyBridge, error: unknown, info?: CrReactErrorInfo): void {
  const {message, stack} = describeError(error);
  const componentStack = info?.componentStack ?? "";
  console.error("creact: react uncaught error (tree destroyed)", message, stack, componentStack);
  const fatal: CrRuntimeCommand = {type: "ui/fatal-error", message, stack, componentStack};
  try {
    bridge.dispatch(fatal);
  } catch (reportFailure) {
    console.error("creact: failed to report fatal error to host", reportFailure);
  }
}

function devOverlayOn(element: ReactNode): ReactNode {
  return process.env.NODE_ENV === "production" ? element : withDevOverlay(element);
}

function createRootContainer(): CrRootContainer {
  const hostHandle = opCreate("box", ROOT_BOX_PROPS);
  opSetRoot(hostHandle);
  flushCommands();

  const container = emptyRootContainer(hostHandle);
  trackRootContainer(container);

  return container;
}

function unmountSynchronously(fiberRoot: CrFiberRoot): void {
  reconciler.updateContainerSync(null, fiberRoot, null, null);
  reconciler.flushSyncWork();
  reconciler.flushPassiveEffects();
}

export function createRoot(options: CrCreateRootOptions = {}): CrRoot {
  const bridge: CrAnyBridge = options.bridge ?? new LocalBridge();
  const container = createRootContainer();
  const fiberRoot = createFiberRoot(container, options.identifierPrefix ?? IDENTIFIER_PREFIX, {
    onUncaughtError(error, info) {
      reportFatalError(bridge, error, info);
      options.onUncaughtError?.(error, info);
    },
    onCaughtError: options.onCaughtError ?? logReactError,
    onRecoverableError: options.onRecoverableError ?? logReactError,
  });
  let mounted = true;

  return {
    render(element: ReactNode): void {
      if (!mounted) throw new Error("creact: cannot render after unmount()");

      reconciler.updateContainer(createElement(BridgeProvider, {bridge}, devOverlayOn(element)), fiberRoot, null, null);
    },
    unmount(): void {
      if (!mounted) return;

      mounted = false;
      unmountSynchronously(fiberRoot);
      untrackRootContainer(container);
      releaseTopLayerRoot(container);
      opDestroy(container.hostHandle);
      flushCommands();
      bridge.dispose?.();
    },
  };
}
