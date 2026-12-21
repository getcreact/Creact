import {attachElement, elementMounted, elementReleased, elementUpdated, prepareElement, propsForRefresh, propsForUpdate, reactPropsOf} from "./elements/element-record.js";
import {collectEventHandlers} from "./event-handlers.js";
import {noteEventHandlers} from "./event-interest.js";
import {needFeature} from "./features.js";
import {opAppendChild, opCreate} from "./host-ops.js";
import {hostPropsForNode} from "./host-props.js";
import type {CrEventHandlerMap, CrInstance} from "./instance-types.js";
import {absorbsChildren, hostPropsFor, isTextSpan} from "./nested-text.js";
import {isMaterialized, UNMATERIALIZED} from "./node.js";
import {applyHostProps, refreshHostProps, refreshTextOwner} from "./node-props.js";
import {forgetNode, registerNode} from "./node-registry.js";
import {type CrPropsChange, propsChange} from "./props-equality.js";
import {forgetPseudoState} from "./pseudo-state.js";
import {forgetSvg, createSvgRoot, prepareSvgMarkup} from "./svg/vector-host.js";
import {classKeyOf} from "./style/class-list.js";
import {classNameHasVariants} from "./style/variants.js";
import {dependsOnTree, forgetTreeDependencies, noteElementUpdated, restyleNode, trackTreeDependencies} from "./tree-dependents.js";
import type {CrPrimitiveType} from "./types.js";

function createInstanceRecord(type: CrPrimitiveType, kind: CrInstance["kind"], props: Record<string, unknown>): CrInstance {
  return {
    type,
    kind,
    hostHandle: UNMATERIALIZED,
    rawProps: props,
    classKey: classKeyOf(props.className),
    hostProps: hostPropsForNode(type, props, kind),
    parent: null,
    children: [],
    handlers: handlersOf(props),
    variantState: {},
    hasVariants: classNameHasVariants(props.className),
    hidden: false,
    svg: type === "svg" ? createSvgRoot() : null,
    element: null,
  };
}

export function createElementInstance(type: string, props: Record<string, unknown>, fiber: unknown = null): CrInstance {
  const element = prepareElement(type, props, fiber);
  const node = createInstanceRecord(element.primitive, "element", element.props);
  if (node.handlers) needFeature("handlers", "an event handler prop");
  attachElement(node, element.record);

  return node;
}

export function createTextInstance(text: string): CrInstance {
  return createInstanceRecord("text", "text", {children: text});
}

function resolveInTree(node: CrInstance, drawsChildren: boolean): void {
  if (drawsChildren || dependsOnTree(node)) node.hostProps = hostPropsFor(node);
}

export function materialize(node: CrInstance): number {
  if (isMaterialized(node)) return node.hostHandle;

  const drawsChildren = isTextSpan(node) || absorbsChildren(node);
  if (drawsChildren) {
    for (const child of node.children) if (child.kind === "element") materialize(child);
  }

  resolveInTree(node, drawsChildren);
  if (node.svg) prepareSvgMarkup(node);
  node.hostHandle = opCreate(node.type, node.hostProps);
  if (node.kind === "element") {
    registerNode(node);
    trackTreeDependencies(node);
  }

  if (!drawsChildren) {
    for (const child of node.children) opAppendChild(node.hostHandle, materialize(child));
  }

  if (node.kind === "element") elementMounted(node);

  return node.hostHandle;
}

function updateClassKey(node: CrInstance, props: Record<string, unknown>): string {
  const before = node.classKey;
  node.classKey = classKeyOf(props.className);
  node.hasVariants = classNameHasVariants(props.className);

  return before;
}

function strongerChange(a: CrPropsChange, b: CrPropsChange): CrPropsChange {
  if (a === "rendered" || b === "rendered") return "rendered";

  return a === "handlers" || b === "handlers" ? "handlers" : "none";
}

function handlersOf(props: Record<string, unknown>): CrEventHandlerMap | null {
  const handlers = collectEventHandlers(props);
  if (handlers) noteEventHandlers(handlers);

  return handlers;
}

function keepRenderedProps(node: CrInstance, props: Record<string, unknown>, change: CrPropsChange): void {
  node.rawProps = props;
  if (change === "handlers") node.handlers = handlersOf(props);
}

export function updateElementInstance(node: CrInstance, props: Record<string, unknown>): void {
  const beforeReact = reactPropsOf(node);
  const next = propsForUpdate(node, props);
  const reactChange = propsChange(beforeReact, props);
  const change = reactChange === "rendered" ? reactChange : strongerChange(reactChange, propsChange(node.rawProps, next, beforeReact, props));
  if (change !== "rendered") {
    keepRenderedProps(node, next, change);

    return;
  }

  applyElementProps(node, next);
  elementUpdated(node, beforeReact);
}

export function refreshElement(node: CrInstance): void {
  const props = propsForRefresh(node);
  if (props) applyElementProps(node, props);
}

function applyElementProps(node: CrInstance, props: Record<string, unknown>): void {
  const beforeProps = node.rawProps;
  node.rawProps = props;
  node.handlers = handlersOf(props);
  const before = updateClassKey(node, props);
  restyleNode(node);
  refreshTextOwner(node);
  if (!isMaterialized(node)) return;

  trackTreeDependencies(node);
  noteElementUpdated(node, beforeProps, before);
}

export function updateTextInstance(node: CrInstance, text: string): void {
  node.rawProps = {children: text};
  refreshHostProps(node);
  refreshTextOwner(node);
}

export function resetTextContent(node: CrInstance): void {
  if (absorbsChildren(node)) {
    refreshHostProps(node);

    return;
  }

  const {text: _cleared, ...rest} = node.hostProps;
  applyHostProps(node, rest);
}

export function releaseNode(node: CrInstance): void {
  if (node.kind === "element") elementReleased(node);
  if (node.svg) forgetSvg(node);
  forgetNode(node);
  forgetTreeDependencies(node);
  forgetPseudoState(node.hostHandle);
}

export function releaseSubtree(node: CrInstance): void {
  releaseNode(node);
  for (const child of node.children) releaseSubtree(child);
}
