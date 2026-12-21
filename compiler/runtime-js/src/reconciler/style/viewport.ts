import type {CrColorScheme, CrViewportDims} from "./types.js";

const NO_VIEWPORT: CrViewportDims = Object.freeze({width: 0, height: 0});

let viewportVersion = 0;

export function noteViewportChanged(): void {
  viewportVersion++;
}

export function currentViewportVersion(): number {
  return viewportVersion;
}

export function getViewport(): CrViewportDims {
  const v = globalThis.__cr_viewport;
  if (v && typeof v.width === "number" && typeof v.height === "number") {
    return v;
  }

  return NO_VIEWPORT;
}

export function deviceScaleOf(viewport: CrViewportDims): number {
  const scale = viewport.deviceScale;

  return typeof scale === "number" && Number.isFinite(scale) && scale > 0 ? scale : 1;
}

export function viewportColorScheme(viewport: CrViewportDims): CrColorScheme {
  return viewport.colorScheme === "dark" ? "dark" : "light";
}
