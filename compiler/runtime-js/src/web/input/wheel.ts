import type {CrDomEventLike, CrDomWindow} from "../types.js";
import {roundToHundredths} from "./event-json.js";

const LINE_HEIGHT_PX = 16;

const DOM_DELTA_LINE = 1;

const DOM_DELTA_PAGE = 2;

function wheelPixels(delta: number | undefined, mode: number | undefined, page: number): number {
  const pixels = typeof delta === "number" ? delta : 0;
  if (mode === DOM_DELTA_LINE) return pixels * LINE_HEIGHT_PX;

  if (mode === DOM_DELTA_PAGE) return pixels * page;

  return pixels;
}

export default function wheelDeltas(event: CrDomEventLike, window: CrDomWindow): Record<string, number> {
  return {
    deltaX: roundToHundredths(wheelPixels(event.deltaX, event.deltaMode, window.innerWidth)),
    deltaY: roundToHundredths(wheelPixels(event.deltaY, event.deltaMode, window.innerHeight)),
    deltaMode: 0,
  };
}
