import {opSetProps} from "./host-ops.js";
import {shallowDiff} from "./host-props.js";
import type {CrInstance} from "./instance-types.js";
import {hostPropsFor, hostPropsWithFreshText, isTextSpan, textOwnerOf} from "./nested-text.js";
import {isMaterialized} from "./node.js";
import {ancestorWatchOf} from "./style/context-matcher.js";
import {tagOfProps} from "./style/element-tag.js";

const HIDDEN = {display: "none"} as const;

function propsAsSent(node: CrInstance, props: Record<string, unknown>): Record<string, unknown> {
  return node.hidden ? {...props, ...HIDDEN} : props;
}

export function applyHostProps(node: CrInstance, next: Record<string, unknown>): void {
  const diff = isMaterialized(node) ? shallowDiff(propsAsSent(node, node.hostProps), propsAsSent(node, next)) : null;
  if (diff) opSetProps(node.hostHandle, diff);

  node.hostProps = next;
}

export function refreshHostProps(node: CrInstance): void {
  const displayBefore = node.hostProps.display;
  applyHostProps(node, hostPropsFor(node));
  if (node.hostProps.display !== displayBefore && isTextSpan(node)) refreshTextOwner(node);
}

function styleReadsChildren(node: CrInstance): boolean {
  const watch = ancestorWatchOf(node.classKey, tagOfProps(node.rawProps));

  return watch !== null && (watch.structure || watch.has);
}

export function refreshTextOwner(node: CrInstance): void {
  const owner = textOwnerOf(node);
  if (!owner) return;

  if (styleReadsChildren(owner)) refreshHostProps(owner);
  else applyHostProps(owner, hostPropsWithFreshText(owner));
}

function setHidden(node: CrInstance, hidden: boolean, sent: Record<string, unknown>): void {
  if (node.hidden === hidden) return;

  node.hidden = hidden;
  if (isMaterialized(node)) opSetProps(node.hostHandle, sent);

  if (!isMaterialized(node) || isTextSpan(node)) refreshTextOwner(node);
}

export function hideNode(node: CrInstance): void {
  setHidden(node, true, HIDDEN);
}

export function unhideNode(node: CrInstance): void {
  setHidden(node, false, {display: node.hostProps.display ?? null});
}
