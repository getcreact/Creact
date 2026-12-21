import type {CrViewportDims} from "../../reconciler/style/types.js";
import type {CrKeyframesTable} from "../css/keyframes.js";
import type {CrHostDrivers, CrStyleTables, CrWebHost} from "./types.js";

const webHostGlobals = globalThis as typeof globalThis & {
  __cr_keyframes?: CrKeyframesTable;
  __cr_host?: CrWebHost;
};

export function publishViewport(viewport: CrViewportDims): void {
  globalThis.__cr_viewport = viewport;
  globalThis.__cr_invalidateViewport?.();
}

export function publishTables(tables: CrStyleTables, viewport: CrViewportDims): void {
  globalThis.__cr_styles = tables.styles;
  globalThis.__cr_styles_mq = tables.mq;
  globalThis.__cr_vars = tables.vars;
  webHostGlobals.__cr_keyframes = tables.keyframes;
  globalThis.__cr_now = () => Date.now();
  globalThis.__cr_viewport = viewport;
  globalThis.__cr_onTablesChanged?.();
}

export function publishHost(host: CrWebHost, drivers: CrHostDrivers): void {
  globalThis.__cr_engine = drivers.engine;
  globalThis.__cr_input = drivers.input;
  globalThis.__cr_native = drivers.native;
  webHostGlobals.__cr_host = host;
}

export function releaseHost(host: CrWebHost, drivers: CrHostDrivers): void {
  if (globalThis.__cr_engine === drivers.engine) globalThis.__cr_engine = undefined;

  if (globalThis.__cr_input === drivers.input) globalThis.__cr_input = undefined;

  if (globalThis.__cr_native === drivers.native) globalThis.__cr_native = undefined;

  if (webHostGlobals.__cr_host === host) webHostGlobals.__cr_host = undefined;
}
