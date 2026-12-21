import type {CrNodeRect} from "../native-api/types.js";
import type {CrClientPoint, CrDomElement, CrDomRect, CrPoint} from "./types.js";

export function toStagePoint(stage: CrDomElement, scale: number, point: CrClientPoint): CrPoint {
  const origin = stage.getBoundingClientRect();

  return {x: (point.clientX - origin.left) / scale, y: (point.clientY - origin.top) / scale};
}

function rectWithin(origin: CrDomRect, rect: CrDomRect, scale: number): CrNodeRect {
  return {
    x: (rect.left - origin.left) / scale,
    y: (rect.top - origin.top) / scale,
    w: rect.width / scale,
    h: rect.height / scale,
  };
}

export function stageRectOf(stage: CrDomElement, element: CrDomElement, scale: number): CrNodeRect {
  return rectWithin(stage.getBoundingClientRect(), element.getBoundingClientRect(), scale);
}

export function stageRectsOf(stage: CrDomElement, element: CrDomElement, scale: number): CrNodeRect[] {
  const rects = element.getClientRects?.();
  if (!rects) return [stageRectOf(stage, element, scale)];

  const origin = stage.getBoundingClientRect();

  return Array.from(rects, (rect) => rectWithin(origin, rect, scale));
}
