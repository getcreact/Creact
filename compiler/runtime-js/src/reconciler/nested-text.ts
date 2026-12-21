import {canCollapseTextChildren, hostPropsForNode, ownTextOf} from "./host-props.js";
import type {CrInstance, CrParent} from "./instance-types.js";
import {isHostInstance, isMaterialized} from "./node.js";
import {tagOfProps} from "./style/element-tag.js";

export const TEXT_LINE_BREAK = "\u2028";

export function absorbsChildren(node: CrParent): boolean {
  return isHostInstance(node) && node.kind === "element" && node.type === "text";
}

export function textOwnerOf(node: CrInstance): CrInstance | null {
  let owner: CrInstance | null = null;
  for (let parent = node.parent; parent && isHostInstance(parent); parent = parent.parent) {
    if (absorbsChildren(parent)) owner = parent;
  }

  return owner;
}

export function isAbsorbedBy(parent: CrParent): boolean {
  return absorbsChildren(parent) || (isHostInstance(parent) && textOwnerOf(parent) !== null);
}

export function isTextSpan(node: CrInstance): boolean {
  return node.kind === "element" && textOwnerOf(node) !== null;
}

function isLineBreak(node: CrInstance): boolean {
  return node.kind === "element" && tagOfProps(node.rawProps) === "br";
}

function isDisplayed(node: CrInstance): boolean {
  return !node.hidden && node.hostProps.display !== "none";
}

function ownText(node: CrInstance): string {
  if (node.kind === "text") return String(node.rawProps.children ?? "");

  if (isLineBreak(node)) return TEXT_LINE_BREAK;

  return ownTextOf(node.rawProps);
}

interface CrRunsBuilder {
  text: string;
  readonly spans: number[];
}

function appendContent(node: CrInstance, parent: number, out: CrRunsBuilder): void {
  if (node.children.length > 0 && !isLineBreak(node)) collectRuns(node.children, parent, out);
  else out.text += ownText(node);
}

function appendSpan(node: CrInstance, parent: number, out: CrRunsBuilder): void {
  const index = out.spans.length / 4;
  const start = out.text.length;
  out.spans.push(node.hostHandle, parent, start, start);
  appendContent(node, index, out);
  out.spans[index * 4 + 3] = out.text.length;
}

function collectRuns(nodes: readonly CrInstance[], parent: number, out: CrRunsBuilder): void {
  for (const node of nodes) {
    if (!isDisplayed(node)) continue;

    if (node.kind === "element" && isMaterialized(node)) appendSpan(node, parent, out);
    else appendContent(node, parent, out);
  }
}

function textRunsOf(owner: CrInstance): {text: string; runs: string} {
  const out: CrRunsBuilder = {text: "", spans: []};
  collectRuns(owner.children, -1, out);

  return {text: out.text, runs: out.spans.join(",")};
}

function drawsTextRuns(node: CrInstance): boolean {
  return absorbsChildren(node) && !canCollapseTextChildren(node.rawProps.children);
}

function setTextRuns(props: Record<string, unknown>, owner: CrInstance): void {
  const {text, runs} = textRunsOf(owner);
  props.text = text;
  if (runs.length > 0) props.textRuns = runs;
  else delete props.textRuns;
}

export function hostPropsFor(node: CrInstance): Record<string, unknown> {
  const props = hostPropsForNode(node.type, node.rawProps, node.kind, node.variantState, node);
  const runs = drawsTextRuns(node);
  const mayDrawText = runs || "text" in props || "textRuns" in props;
  if (mayDrawText && isTextSpan(node)) {
    delete props.text;
    delete props.textRuns;
  } else if (runs) {
    setTextRuns(props, node);
  }

  if (node.svg) props.markup = node.svg.markup;

  return props;
}

export function hostPropsWithFreshText(owner: CrInstance): Record<string, unknown> {
  if (!drawsTextRuns(owner)) return hostPropsFor(owner);

  const props = {...owner.hostProps};
  setTextRuns(props, owner);

  return props;
}
