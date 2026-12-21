import type {CrInstance, CrParent} from "./instance-types.js";
import {isHostInstance} from "./node.js";
import {nodeForHandle} from "./node-registry.js";
import {restyleDescendantsWatching, restyleHasDependents, restyleNode, restyleSiblingsWatching} from "./tree-dependents.js";
import {classSetOf} from "./style/class-list.js";
import {contextFacts, isStateWatched, tagRulesAreStateSensitive} from "./style/context-matcher.js";
import {tagOfProps} from "./style/element-tag.js";
import type {CrVariantFlags} from "./style/types.js";

export type CrFocusCause = "keyboard" | "pointer" | "programmatic";

type CrStateEvent = Readonly<Record<string, unknown>>;

type CrModality = "keyboard" | "pointer";

const FLAG_NAMES = ["hover", "focus", "active", "focusVisible", "focusWithin"] as const;

const KEY_EVENTS: ReadonlySet<string> = new Set(["keyDown", "keyUp"]);

const TEXT_FIELD_TAGS: ReadonlySet<string> = new Set(["input", "textarea"]);

let focusedHandle: number | null = null;

let activeHandles: number[] = [];

let modality: CrModality = "pointer";

export function currentFocusHandle(): number | null {
  return focusedHandle;
}

function sameFlags(a: CrVariantFlags, b: CrVariantFlags): boolean {
  return FLAG_NAMES.every((name) => !!a[name] === !!b[name]);
}

function reactsToOwnState(node: CrInstance): boolean {
  return node.hasVariants || tagRulesAreStateSensitive(tagOfProps(node.rawProps));
}

function applyToNode(node: CrInstance, partial: CrVariantFlags): void {
  const next = {...node.variantState, ...partial};
  if (sameFlags(next, node.variantState)) return;

  node.variantState = next;
  if (reactsToOwnState(node)) restyleNode(node);

  if (isStateWatched(node.classKey)) restyleDescendantsWatching(node, classSetOf(node.classKey), true);

  restyleSiblingsWatching(node);
  restyleHasDependents(node);
}

function applyPseudoState(handle: number, partial: CrVariantFlags): void {
  const node = nodeForHandle(handle);
  if (node) applyToNode(node, partial);
}

function ancestorsOf(handle: number | null): CrInstance[] {
  const out: CrInstance[] = [];
  const node = handle === null ? undefined : nodeForHandle(handle);
  for (let parent: CrParent | null | undefined = node?.parent; parent && isHostInstance(parent); parent = parent.parent) out.push(parent);

  return out;
}

function moveFocusWithin(from: number | null, to: number | null): void {
  if (!contextFacts()?.focusWithin) return;

  const gaining = new Set(ancestorsOf(to));
  for (const node of ancestorsOf(from)) if (!gaining.has(node)) applyToNode(node, {focusWithin: false});
  for (const node of gaining) applyToNode(node, {focusWithin: true});
}

function isTextField(handle: number): boolean {
  const node = nodeForHandle(handle);
  if (!node) return false;

  const tag = tagOfProps(node.rawProps);

  return tag !== undefined ? TEXT_FIELD_TAGS.has(tag) : node.type === "textinput";
}

function focusVisibleFor(handle: number, event: CrStateEvent | undefined): boolean {
  if (typeof event?.focusVisible === "boolean") return event.focusVisible;

  if (isTextField(handle) || event?.cause === "keyboard") return true;

  return event?.cause !== "pointer" && modality === "keyboard";
}

function clearFocus(handle: number): void {
  applyPseudoState(handle, {focus: false, focusVisible: false});
}

function moveFocusTo(handle: number, event?: CrStateEvent): void {
  const previous = focusedHandle;
  if (previous !== null && previous !== handle) clearFocus(previous);

  focusedHandle = handle;
  applyPseudoState(handle, {focus: true, focusVisible: focusVisibleFor(handle, event)});
  if (previous !== handle) moveFocusWithin(previous, handle);
}

function isAncestorOfLastPressed(handle: number): boolean {
  const last = activeHandles[activeHandles.length - 1];
  const pressed = last === undefined ? undefined : nodeForHandle(last);
  for (let parent = pressed?.parent; parent; parent = parent.parent) if (parent.hostHandle === handle) return true;

  return false;
}

function releaseAll(): void {
  for (const handle of activeHandles) applyPseudoState(handle, {active: false});
  activeHandles = [];
}

function pressDown(handle: number): void {
  modality = "pointer";
  if (!isAncestorOfLastPressed(handle)) releaseAll();

  activeHandles.push(handle);
  applyPseudoState(handle, {active: true});
}

function release(handle: number): void {
  if (activeHandles.length === 0) applyPseudoState(handle, {active: false});
  else releaseAll();
}

function blur(handle: number): void {
  clearFocus(handle);
  if (focusedHandle !== handle) return;

  focusedHandle = null;
  moveFocusWithin(handle, null);
}

const PSEUDO_STATE_TRANSITIONS = new Map<string, (handle: number, event?: CrStateEvent) => void>([
  ["pointerEnter", (handle) => applyPseudoState(handle, {hover: true})],
  ["pointerLeave", (handle) => applyPseudoState(handle, {hover: false, active: false})],
  ["pointerDown", pressDown],
  ["pointerUp", release],
  ["focus", moveFocusTo],
  ["blur", blur],
]);

export function updatePseudoStateFromEvent(handle: number, eventType: string, event?: CrStateEvent): void {
  if (KEY_EVENTS.has(eventType)) modality = "keyboard";

  PSEUDO_STATE_TRANSITIONS.get(eventType)?.(handle, event);
}

function holdsNode(subtree: CrInstance, handle: number): boolean {
  for (let node: CrParent | null | undefined = nodeForHandle(handle); node && isHostInstance(node); node = node.parent) {
    if (node === subtree) return true;
  }

  return false;
}

export function releaseFocusInside(subtree: CrInstance): void {
  if (focusedHandle === null || !holdsNode(subtree, focusedHandle)) return;

  moveFocusWithin(focusedHandle, null);
  focusedHandle = null;
}

export function forgetPseudoState(handle: number): void {
  if (focusedHandle === handle) focusedHandle = null;

  activeHandles = activeHandles.filter((active) => active !== handle);
}

export function resetPseudoState(): void {
  focusedHandle = null;
  activeHandles = [];
  modality = "pointer";
}
