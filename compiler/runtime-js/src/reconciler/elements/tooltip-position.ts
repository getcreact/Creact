import {platformValues} from "../style/platform-values.js";

const OFFSET_X = 10;

const OFFSET_Y = 18;

const EDGE = 4;

export interface CrTooltipPlacement {
  readonly left: number;
  readonly top: number;
}

export function tooltipPosition(x: number, y: number, width: number, height: number, viewWidth: number, viewHeight: number): CrTooltipPlacement {
  let left = x + OFFSET_X;
  let top = y + OFFSET_Y;
  if (viewWidth > 0 && left + width > viewWidth - EDGE) left = viewWidth - EDGE - width;

  if (viewHeight > 0 && top + height > viewHeight - EDGE) top = y - EDGE - height;

  return {left: Math.max(EDGE, left), top: Math.max(EDGE, top)};
}

export function tooltipPositionInViewport(x: number, y: number, width: number, height: number): CrTooltipPlacement {
  const platform = platformValues();

  return tooltipPosition(x, y, width, height, platform.width, platform.height);
}
