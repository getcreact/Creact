import {elementState} from "./elements/element-record.js";
import {registerElementBehavior} from "./elements/registry.js";
import type {CrElementBehavior} from "./elements/types.js";
import {opAppendChild, opCreate, opDestroy, opRemoveChild} from "./host-ops.js";
import type {CrInstance, CrParent, CrRootContainer, CrTopLayerHooks} from "./instance-types.js";
import {refreshElement} from "./instances.js";
import {emptyRootContainer, isHostInstance} from "./node.js";
import {currentRoot, setTopLayerHooks} from "./top-layer-root.js";

export const TOP_LAYER_PROP = "__crTopLayer";

const MODAL_PROP = "__crModal";

const CONTAINER_PROPS = {
  position: "absolute",
  left: 0,
  top: 0,
  right: 0,
  bottom: 0,
  pointerEvents: "none",
} as const;

interface CrTopLayerState {
  installed: boolean;
  containers: Map<CrRootContainer | null, CrRootContainer>;
  owners: Map<CrRootContainer, CrRootContainer | null>;
  order: number;
  stack: CrInstance[];
}

const layer: CrTopLayerState = {
  installed: false,
  containers: new Map(),
  owners: new Map(),
  order: 0,
  stack: [],
};

function rootReleased(root: CrRootContainer): void {
  const container = layer.containers.get(root);
  if (!container) return;

  layer.containers.delete(root);
  layer.owners.delete(container);
  opRemoveChild(root.hostHandle, container.hostHandle);
  opDestroy(container.hostHandle);
}

function rootEntered(root: CrRootContainer): void {
  const orphan = layer.containers.get(null);
  if (!orphan || layer.containers.has(root)) return;

  layer.containers.delete(null);
  layer.containers.set(root, orphan);
  layer.owners.set(orphan, root);
  opAppendChild(root.hostHandle, orphan.hostHandle);
}

function dropFromStack(node: CrInstance): void {
  layer.stack = layer.stack.filter((entry) => entry !== node);
}

function rootContainerOf(node: CrInstance): CrRootContainer | null {
  let parent: CrParent | null = node.parent;
  while (parent && isHostInstance(parent)) parent = parent.parent;

  return parent;
}

function appRootOf(node: CrInstance): CrRootContainer | null {
  const root = rootContainerOf(node);
  if (!root) return currentRoot();

  const owner = layer.owners.get(root);

  return owner === undefined ? root : owner;
}

function createContainer(root: CrRootContainer | null): CrRootContainer {
  const handle = opCreate("box", {...CONTAINER_PROPS});
  if (root) opAppendChild(root.hostHandle, handle);
  const container = emptyRootContainer(handle);
  layer.containers.set(root, container);
  layer.owners.set(container, root);

  return container;
}

function containerFor(root: CrRootContainer | null): CrRootContainer {
  installTopLayer();

  return layer.containers.get(root) ?? createContainer(root);
}

export function topLayerContainer(owner?: CrInstance): CrRootContainer {
  return containerFor(owner ? appRootOf(owner) : currentRoot());
}

export function rootTopLayerContainer(root: CrRootContainer): CrRootContainer {
  return containerFor(root);
}

export function isTopLayerContainer(parent: CrParent): boolean {
  return !isHostInstance(parent) && layer.owners.has(parent);
}

export function promoteToTopLayer(node: CrInstance, modal = false): void {
  installTopLayer();
  const state = elementState(node);
  state.topLayer = ++layer.order;
  state.topLayerModal = modal;
  dropFromStack(node);
  layer.stack.push(node);
  refreshElement(node);
}

export function removeFromTopLayer(node: CrInstance): void {
  const state = elementState(node);
  if (state.topLayer === undefined) return;

  delete state.topLayer;
  delete state.topLayerModal;
  dropFromStack(node);
  refreshElement(node);
}

export function isInTopLayer(node: CrInstance): boolean {
  return elementState(node).topLayer !== undefined;
}

export function topmostModal(): CrInstance | null {
  for (let i = layer.stack.length - 1; i >= 0; i--) {
    const node = layer.stack[i];
    if (node && elementState(node).topLayerModal) return node;
  }

  return null;
}

const everyElementBehavior: CrElementBehavior = {
  props(props, state) {
    if (state.topLayer === undefined) return props;

    return {...props, [TOP_LAYER_PROP]: state.topLayer, [MODAL_PROP]: !!state.topLayerModal};
  },
  released(node) {
    if (layer.stack.includes(node)) dropFromStack(node);
  },
};

function inserted(parent: CrParent, child: CrInstance): void {
  if (isTopLayerContainer(parent) && child.kind === "element") promoteToTopLayer(child);
}

function reset(): void {
  layer.containers.clear();
  layer.owners.clear();
  layer.order = 0;
  layer.stack = [];
}

const hooks: CrTopLayerHooks = {
  isLayerContainer: (container) => layer.owners.has(container),
  rootEntered,
  rootReleased,
  inserted,
  reset,
};

function installTopLayer(): void {
  if (layer.installed) return;

  layer.installed = true;
  setTopLayerHooks(hooks);
  registerElementBehavior("*", everyElementBehavior);
}
