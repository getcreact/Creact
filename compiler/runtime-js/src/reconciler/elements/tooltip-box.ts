import {appendChild, appendInitialChild, removeChild} from "../children.js";
import {flushCommands} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {createElementInstance, updateElementInstance} from "../instances.js";
import {TAG_PROP} from "../style/element-tag.js";
import {platformValues} from "../style/platform-values.js";
import {promoteToTopLayer, topLayerContainer} from "../top-layer.js";
import {isMounted} from "./element-tree.js";
import {tooltipPositionInViewport} from "./tooltip-position.js";
import {type CrShownTooltip, TooltipPart} from "./types.js";

function measuredRect(handle: number): {w: number; h: number} | null {
  const rect = globalThis.__cr_native?.getNodeRect?.(handle);

  return rect && rect.w > 0 && rect.h > 0 ? rect : null;
}

export function canMeasureTooltips(): boolean {
  return typeof globalThis.__cr_native?.getNodeRect === "function";
}

export function showTooltip(owner: CrInstance, text: string, x: number, y: number): CrShownTooltip {
  const scheme = platformValues().colorScheme;
  const at = tooltipPositionInViewport(x, y, 0, 0);
  const props: Record<string, unknown> = {
    [TAG_PROP]: TooltipPart.Box,
    "data-cr-scheme": scheme,
    style: canMeasureTooltips() ? {...at, opacity: 0} : at,
  };
  const box = createElementInstance("box", props);
  const label = createElementInstance("text", {
    [TAG_PROP]: TooltipPart.Text,
    "data-cr-scheme": scheme,
    children: text,
  });
  appendInitialChild(box, label);
  promoteToTopLayer(box);
  appendChild(topLayerContainer(owner), box);
  flushCommands();

  return {owner, box, props};
}

function restyle(tip: CrShownTooltip, style: Record<string, unknown>): void {
  tip.props = {...tip.props, style: {...(tip.props.style as object), ...style}};
  updateElementInstance(tip.box, tip.props);
  flushCommands();
}

export function placeMeasuredTooltip(tip: CrShownTooltip, x: number, y: number): void {
  if (!isMounted(tip.box)) return;

  const rect = measuredRect(tip.box.hostHandle);
  const at = rect ? tooltipPositionInViewport(x, y, rect.w, rect.h) : null;
  restyle(tip, at ? {...at, opacity: 1} : {opacity: 1});
}

export function removeTooltip(tip: CrShownTooltip): void {
  const parent = tip.box.parent;
  if (!parent) return;

  removeChild(parent, tip.box);
  flushCommands();
}
