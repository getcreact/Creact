import {createContext} from "react";
import {closeCommitBatch, openCommitBatch} from "./commit-batch.js";
import {removeAllChildren} from "./children.js";
import {getCurrentEventPriority, getCurrentUpdatePriority, resolveUpdatePriority, setCurrentUpdatePriority} from "./event-priority.js";
import {flushCommands} from "./host-ops.js";
import {canCollapseTextChildren} from "./host-props.js";
import {
  appendHostChild,
  appendInitialHostChild,
  createHostInstance,
  createHostText,
  hideHostInstance,
  insertHostChild,
  publicInstanceOfHost,
  releaseHostInstance,
  removeHostChild,
  resetHostForm,
  resetHostText,
  unhideHostInstance,
  updateHostProps,
  updateHostText,
} from "./host-tree.js";
import {installInputRouter} from "./input-router.js";
import type {CrHostInstance, CrParent} from "./instance-types.js";
import {installStyleReapply} from "./reapply.js";
import {drawsVectors, flushSvgMarkup} from "./svg/vector-host.js";
import {enterRoot} from "./top-layer-root.js";
import type {CrPrimitiveType} from "./types.js";

type CrProps = Record<string, unknown>;

interface CrHostContext {
  readonly inSvg: boolean;
}

interface CrTransitionStatus {
  pending: boolean;
  data: null;
  method: null;
  action: null;
}

const ROOT_HOST_CONTEXT: CrHostContext = {inSvg: false};

const SVG_HOST_CONTEXT: CrHostContext = {inSvg: true};

const NOT_PENDING_TRANSITION: CrTransitionStatus = {
  pending: false,
  data: null,
  method: null,
  action: null,
};

const HostTransitionContext = createContext<CrTransitionStatus>(NOT_PENDING_TRANSITION);

const NO_TIMEOUT = -1;

const NO_EVENT_TIMESTAMP = -1.1;

function shouldSetTextContent(type: CrPrimitiveType, props: CrProps): boolean {
  return (type === "text" || type === "textinput") && canCollapseTextChildren(props.children);
}

function resetAfterCommit(): void {
  closeCommitBatch();
  flushSvgMarkup();
  flushCommands();
}

const scheduleMicrotask: (task: () => void) => void = typeof queueMicrotask === "function" ? queueMicrotask : (task) => Promise.resolve().then(task);

function noop(): void {}

const rendererFlags = {
  supportsMutation: true,
  supportsPersistence: false,
  supportsHydration: false,
  supportsMicrotasks: true,
  isPrimaryRenderer: true,
  warnsIfNotActing: false,
  noTimeout: NO_TIMEOUT,
  NotPendingTransition: NOT_PENDING_TRANSITION,
  HostTransitionContext,
};

const commitLifecycle = {
  getRootHostContext(container: CrParent): CrHostContext {
    enterRoot(container);
    installInputRouter();
    installStyleReapply();

    return ROOT_HOST_CONTEXT;
  },
  getChildHostContext: (parent: CrHostContext, type: string): CrHostContext => (type === "svg" && drawsVectors() ? SVG_HOST_CONTEXT : parent),
  prepareForCommit(): null {
    openCommitBatch();

    return null;
  },
  resetAfterCommit,
};

const instanceCreation = {
  createInstance: (type: CrPrimitiveType, props: CrProps, _root: unknown, context: CrHostContext, fiber: unknown): CrHostInstance => createHostInstance(type, props, context.inSvg, fiber),
  createTextInstance: (text: string, _root: unknown, context: CrHostContext): CrHostInstance => createHostText(text, context.inSvg),
  appendInitialChild: appendInitialHostChild,
  finalizeInitialChildren: (): boolean => false,
  shouldSetTextContent,
  resetTextContent: resetHostText,
};

const treeMutation = {
  appendChild: appendHostChild,
  appendChildToContainer: appendHostChild,
  insertBefore: insertHostChild,
  insertInContainerBefore: insertHostChild,
  removeChild: removeHostChild,
  removeChildFromContainer: removeHostChild,
  clearContainer: removeAllChildren,
  commitUpdate: (instance: CrHostInstance, _type: string, _old: CrProps, props: CrProps): void => updateHostProps(instance, props),
  commitTextUpdate: (instance: CrHostInstance, _old: string, text: string): void => updateHostText(instance, text),
  hideInstance: hideHostInstance,
  unhideInstance: unhideHostInstance,
  hideTextInstance: hideHostInstance,
  unhideTextInstance: unhideHostInstance,
};

const instanceLookup = {
  getPublicInstance: publicInstanceOfHost,
  getInstanceFromNode: (): null => null,
  getInstanceFromScope: (): null => null,
  detachDeletedInstance: releaseHostInstance,
  resetFormInstance: resetHostForm,
};

const scheduling = {
  scheduleTimeout: (task: () => void, ms: number) => setTimeout(task, ms),
  cancelTimeout: (id: number) => clearTimeout(id),
  scheduleMicrotask,
  getCurrentEventPriority,
  resolveUpdatePriority,
  setCurrentUpdatePriority,
  getCurrentUpdatePriority,
  resolveEventType: (): null => null,
  resolveEventTimeStamp: (): number => NO_EVENT_TIMESTAMP,
  trackSchedulerEvent: noop,
  shouldAttemptEagerTransition: (): boolean => false,
};

const neverSuspends = {
  maySuspendCommit: (): boolean => false,
  maySuspendCommitOnUpdate: (): boolean => false,
  maySuspendCommitInSyncRender: (): boolean => false,
  preloadInstance: (): boolean => true,
  startSuspendingCommit: (): null => null,
  suspendInstance: noop,
  suspendOnActiveViewTransition: noop,
  waitForCommitToBeReady: (): null => null,
  getSuspendedCommitReason: (): null => null,
};

const unusedHooks = {
  preparePortalMount: noop,
  beforeActiveInstanceBlur: noop,
  afterActiveInstanceBlur: noop,
  prepareScopeUpdate: noop,
  requestPostPaintCallback: noop,
};

export const hostConfig = {
  ...rendererFlags,
  ...commitLifecycle,
  ...instanceCreation,
  ...treeMutation,
  ...instanceLookup,
  ...scheduling,
  ...neverSuspends,
  ...unusedHooks,
};
