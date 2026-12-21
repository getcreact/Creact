import {noteEventListener} from "../event-interest.js";
import type {CrInstance} from "../instance-types.js";
import {platformValues} from "../style/platform-values.js";
import {reactPropsOf} from "./element-record.js";
import {isMounted} from "./element-tree.js";
import {registerElementBehavior} from "./registry.js";
import {canMeasureTooltips, placeMeasuredTooltip, removeTooltip, showTooltip} from "./tooltip-box.js";
import {type CrTooltipClock, systemClock} from "./tooltip-clock.js";
import type {CrElementBehavior, CrRoutedEvent, CrShownTooltip} from "./types.js";

export const TOOLTIP_DELAY_MS = 500;

const DISMISSING_EVENTS: ReadonlySet<string> = new Set(["pointerDown", "keyDown", "wheel", "scroll", "contextMenu"]);

interface CrTooltipState {
  readonly clock: CrTooltipClock;
  hovered: CrInstance[];
  pointerX: number;
  pointerY: number;
  timer: unknown;
  pending: CrInstance | null;
  shown: CrShownTooltip | null;
  suppressed: CrInstance | null;
}

function idleTooltips(clock: CrTooltipClock): CrTooltipState {
  return {clock, hovered: [], pointerX: 0, pointerY: 0, timer: null, pending: null, shown: null, suppressed: null};
}

let state = idleTooltips(systemClock);

function titleOf(node: CrInstance): string | undefined {
  const title = reactPropsOf(node).title;

  return typeof title === "string" ? title : undefined;
}

function hasFinePointerHover(): boolean {
  const platform = platformValues();

  return platform.hover === "hover" && platform.pointer === "fine";
}

function cancelPending(): void {
  if (state.timer !== null) state.clock.clearTimeout(state.timer);

  state.timer = null;
  state.pending = null;
}

function hide(): void {
  cancelPending();
  const current = state.shown;
  state.shown = null;
  if (current) removeTooltip(current);
}

function isTipOwner(node: CrInstance): boolean {
  return state.shown?.owner === node || state.pending === node;
}

function forgetHovered(node: CrInstance): void {
  state.hovered = state.hovered.filter((entry) => entry !== node);
}

function innermostHovered(): CrInstance | null {
  state.hovered = state.hovered.filter(isMounted);

  return state.hovered[state.hovered.length - 1] ?? null;
}

function schedule(node: CrInstance): void {
  if (state.timer !== null) state.clock.clearTimeout(state.timer);

  state.pending = node;
  state.timer = state.clock.setTimeout(showPending, TOOLTIP_DELAY_MS);
}

function retarget(): void {
  const next = innermostHovered();
  if (next !== null && next === (state.shown?.owner ?? state.pending)) return;

  hide();
  if (!next || next === state.suppressed || !titleOf(next) || !hasFinePointerHover()) return;

  schedule(next);
}

function placeWhenMeasured(tip: CrShownTooltip, x: number, y: number): void {
  state.clock.frame(() => {
    if (state.shown === tip) placeMeasuredTooltip(tip, x, y);
  });
}

function showPending(): void {
  const node = state.pending;
  state.timer = null;
  state.pending = null;
  if (!node || !isMounted(node)) return;

  const text = titleOf(node);
  if (!text) return;

  const tip = showTooltip(node, text, state.pointerX, state.pointerY);
  state.shown = tip;
  if (canMeasureTooltips()) placeWhenMeasured(tip, state.pointerX, state.pointerY);
}

function notePointer(event: CrRoutedEvent): void {
  if (typeof event.x === "number") state.pointerX = event.x;

  if (typeof event.y === "number") state.pointerY = event.y;
}

function pointerEntered(node: CrInstance, event: CrRoutedEvent): void {
  if (event.pointerType === "touch") return;

  notePointer(event);
  if (titleOf(node) === undefined) return;

  forgetHovered(node);
  state.hovered.push(node);
  retarget();
}

function pointerLeft(node: CrInstance): void {
  if (state.suppressed === node) state.suppressed = null;

  if (!state.hovered.includes(node)) return;

  forgetHovered(node);
  retarget();
}

function dismiss(): void {
  state.suppressed = state.shown?.owner ?? state.pending;
  hide();
}

const hoverTooltipBehavior: CrElementBehavior = {
  event(node, event) {
    const type = event.type;
    if (type === "pointerMove") {
      notePointer(event);
      if (state.pending !== null) schedule(state.pending);
    } else if (type === "pointerEnter") {
      pointerEntered(node, event);
    } else if (type === "pointerLeave") {
      pointerLeft(node);
    } else if (DISMISSING_EVENTS.has(type) && (state.shown !== null || state.pending !== null)) {
      dismiss();
    }
  },
  updated(node, before) {
    if (reactPropsOf(node).title === before.title || !isTipOwner(node)) return;

    hide();
    retarget();
  },
  released(node) {
    if (isTipOwner(node)) hide();

    if (state.suppressed === node) state.suppressed = null;

    forgetHovered(node);
  },
};

export function resetTooltips(clock: CrTooltipClock = systemClock): void {
  cancelPending();
  state = idleTooltips(clock);
}

export function installTooltips(): void {
  registerElementBehavior("*", hoverTooltipBehavior);
  noteEventListener("wheel");
}
