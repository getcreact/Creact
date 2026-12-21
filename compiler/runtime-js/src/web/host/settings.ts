import type {CrViewportDims} from "../../reconciler/style/types.js";
import {configuredModules, layoutModeOf} from "../modules.js";
import type {CrDomWindow} from "../types.js";
import type {CrHostSettings, CrWebHostOptions} from "./types.js";
import {parseBoolish, parseScale} from "./url.js";

const DEFAULT_SIZE: CrViewportDims = {width: 1280, height: 720};

export function viewportSize(window: CrDomWindow): CrViewportDims {
  return {width: Math.max(1, window.innerWidth), height: Math.max(1, window.innerHeight)};
}

export function resolveSettings(options: CrWebHostOptions, window: CrDomWindow): CrHostSettings {
  if (options.screens?.length && !options.screenEventType) {
    throw new Error('createWebHost: screens were given without screenEventType. Name the event the screen buttons should push, e.g. screenEventType: "nav/screen".');
  }

  const fillViewport = options.width === undefined && options.height === undefined;
  const fallback = fillViewport ? viewportSize(window) : DEFAULT_SIZE;
  const prefix = options.storagePrefix ?? "creact.web";

  return {
    fillViewport,
    width: options.width ?? fallback.width,
    height: options.height ?? fallback.height,
    clearColor: options.clearColor ?? "rgb(10, 15, 26)",
    toggleKey: options.debugPanelToggleKey ?? "F9",
    debugPanelPref: {param: "debugpanel", storageKey: `${prefix}.debugpanel`, parse: parseBoolish},
    scalePref: {param: "scale", storageKey: `${prefix}.scale`, parse: parseScale},
    layoutMode: layoutModeOf(options.modules ?? configuredModules()),
  };
}
