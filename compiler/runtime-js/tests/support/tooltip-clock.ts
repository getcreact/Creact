import {afterEach, beforeEach} from "bun:test";
import {act} from "react";

import {resetTooltips} from "../../src/reconciler/elements/tooltip.js";
import {noteViewportChanged} from "../../src/reconciler/style/viewport.js";
import {hostTree, send} from "./elements.js";
import {registeredNodes} from "../../src/reconciler/node-registry.js";

interface CrPendingTimer {
  readonly at: number;
  readonly run: () => void;
  readonly id: number;
}

export interface CrShownTooltip {
  readonly handle: number;
  readonly props: Record<string, unknown>;
  readonly text: unknown;
}

let now = 0;
let timers: CrPendingTimer[] = [];
let frames: (() => void)[] = [];
let nextId = 1;

function nextDueTimer(): CrPendingTimer | undefined {
  return timers.filter((t) => t.at <= now).sort((a, b) => a.at - b.at)[0];
}

export function advance(ms: number): void {
  now += ms;
  act(() => {
    for (let due = nextDueTimer(); due; due = nextDueTimer()) {
      const running = due;
      timers = timers.filter((t) => t !== running);
      running.run();
    }
  });
}

export function runFrame(): void {
  act(() => {
    const queued = frames;
    frames = [];
    for (const run of queued) run();
  });
}

export function installTooltipClockPerTest(): void {
  beforeEach(() => {
    now = 0;
    timers = [];
    frames = [];
    resetTooltips({
      setTimeout: (run, ms) => {
        const id = nextId++;
        timers.push({at: now + ms, run, id});

        return id;
      },
      clearTimeout: (id) => {
        timers = timers.filter((t) => t.id !== id);
      },
      frame: (run) => void frames.push(run),
    });
    noteViewportChanged();
  });

  afterEach(() => {
    resetTooltips();
    noteViewportChanged();
  });
}

export function tooltipOrNull(): CrShownTooltip | null {
  for (const node of registeredNodes()) {
    if (node.rawProps.__crTag !== "cr-tooltip") continue;

    const model = hostTree();
    const box = model.get(node.hostHandle);
    if (!box) return null;

    const [labelHandle] = box.children;
    const label = labelHandle === undefined ? undefined : model.get(labelHandle);

    return {handle: node.hostHandle, props: box.props, text: label?.props.text};
  }

  return null;
}

export function shownTooltip(): CrShownTooltip {
  const tip = tooltipOrNull();
  if (!tip) throw new Error("no tooltip is shown");

  return tip;
}

export function enter(handle: number, x = 50, y = 40): void {
  send(handle, {type: "pointerEnter", x, y, localX: 0, localY: 0, pointerType: "mouse"});
}

export function leave(handle: number): void {
  send(handle, {type: "pointerLeave", x: -1, y: -1, localX: -1, localY: -1});
}
