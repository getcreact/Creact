import type {CrHostParent, CrInstance} from "../instance-types.js";
import {isHostInstance, isMaterialized} from "../node.js";
import {applyHostProps} from "../node-props.js";
import {isSvgRootAttribute, SVG_ELEMENT_TAGS} from "./attributes.js";
import {serializeSvg} from "./serialize.js";
import {type CrSvgRoot, type CrVectorHost, type CrVectorNode, type CrVectorParent, VECTOR_TEXT_TAG} from "./types.js";

const NO_PROPS: Record<string, unknown> = Object.freeze({}) as Record<string, unknown>;

const pendingSvgs = new Set<CrInstance>();

const warnedOrphanTags = new Set<string>();

function isVectorNode(node: unknown): node is CrVectorNode {
  return (node as CrVectorNode | null)?.kind === "vector";
}

function createVectorRoot(): CrSvgRoot {
  return {children: [], markup: ""};
}

function createVectorNode(tag: string, props: Record<string, unknown>): CrVectorNode {
  return {kind: "vector", tag, props, text: "", parent: null, children: [], hidden: false};
}

function createVectorText(text: string): CrVectorNode {
  return {
    kind: "vector",
    tag: VECTOR_TEXT_TAG,
    props: NO_PROPS,
    text,
    parent: null,
    children: [],
    hidden: false,
  };
}

function svgOwnerOf(node: CrHostParent | null): CrInstance | null {
  let parent = node;
  while (parent !== null && isVectorNode(parent)) parent = parent.parent;

  return parent !== null && isHostInstance(parent) && parent.svg !== null ? parent : null;
}

function markDirty(node: CrHostParent | null): void {
  const owner = svgOwnerOf(node);
  if (owner) pendingSvgs.add(owner);
}

function vectorChildrenOf(parent: CrHostParent): CrVectorNode[] | null {
  if (isVectorNode(parent)) return parent.children;

  return isHostInstance(parent) && parent.svg !== null ? parent.svg.children : null;
}

function warnOrphan(tag: string): void {
  if (warnedOrphanTags.has(tag)) return;

  warnedOrphanTags.add(tag);
  console.warn(`creact: <${tag}> only draws inside an <svg>; this one renders nothing`);
}

function detach(child: CrVectorNode): void {
  const previous = child.parent;
  if (previous === null) return;

  const list = vectorChildrenOf(previous);
  const at = list?.indexOf(child) ?? -1;
  if (list && at >= 0) list.splice(at, 1);
  markDirty(previous);
  child.parent = null;
}

function placeVectorChild(parent: CrHostParent, child: CrVectorNode, before: CrVectorNode | null): void {
  detach(child);
  const list = vectorChildrenOf(parent);
  if (list === null) {
    if (child.tag !== VECTOR_TEXT_TAG) warnOrphan(child.tag);

    return;
  }

  const at = before ? list.indexOf(before) : -1;
  if (at >= 0) list.splice(at, 0, child);
  else list.push(child);
  child.parent = parent as CrVectorParent;
  markDirty(child.parent);
}

function removeVectorChild(child: CrVectorNode): void {
  detach(child);
}

function updateVectorProps(node: CrVectorNode, props: Record<string, unknown>): void {
  node.props = props;
  markDirty(node);
}

function updateVectorText(node: CrVectorNode, text: string): void {
  node.text = text;
  markDirty(node);
}

function setVectorHidden(node: CrVectorNode, hidden: boolean): void {
  if (node.hidden === hidden) return;

  node.hidden = hidden;
  markDirty(node);
}

function markSvgChanged(svg: CrInstance): void {
  if (svg.svg !== null) pendingSvgs.add(svg);
}

function prepareSvgMarkup(svg: CrInstance): void {
  pendingSvgs.delete(svg);
  if (svg.svg === null) return;

  svg.svg.markup = serializeSvg(svg.rawProps, svg.svg.children);
  svg.hostProps = {...svg.hostProps, markup: svg.svg.markup};
}

function refreshSvgMarkup(svg: CrInstance): void {
  if (!isMaterialized(svg) || svg.svg === null) return;

  const markup = serializeSvg(svg.rawProps, svg.svg.children);
  if (markup === svg.svg.markup) return;

  svg.svg.markup = markup;
  applyHostProps(svg, {...svg.hostProps, markup});
}

function flushSvgMarkup(): void {
  if (pendingSvgs.size === 0) return;

  for (const svg of pendingSvgs) refreshSvgMarkup(svg);
  pendingSvgs.clear();
}

function forgetSvg(svg: CrInstance): void {
  pendingSvgs.delete(svg);
}

function pendingSvgCount(): number {
  return pendingSvgs.size;
}

function resetVectorTree(): void {
  pendingSvgs.clear();
  warnedOrphanTags.clear();
}

export const vectorTree: CrVectorHost = {
  isVectorTag: (type) => SVG_ELEMENT_TAGS.has(type),
  isRootAttribute: isSvgRootAttribute,
  createSvgRoot: createVectorRoot,
  createNode: createVectorNode,
  createText: createVectorText,
  placeChild: placeVectorChild,
  removeChild: removeVectorChild,
  updateProps: updateVectorProps,
  updateText: updateVectorText,
  setHidden: setVectorHidden,
  markChanged: markSvgChanged,
  prepareMarkup: prepareSvgMarkup,
  flushMarkup: flushSvgMarkup,
  forget: forgetSvg,
  pendingCount: pendingSvgCount,
  reset: resetVectorTree,
};
