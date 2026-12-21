import {afterEach, beforeEach} from "bun:test";

import {invalidateStyleCache, invalidateVarCache} from "../../src/reconciler/style/invalidation.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";

export interface CrStyleGlobals {
  readonly styles?: unknown;
  readonly mq?: unknown;
  readonly vars?: unknown;
  readonly viewport?: unknown;
}

export function setStyleGlobals(globals: CrStyleGlobals): void {
  if ("styles" in globals) hostGlobals.__cr_styles = globals.styles;
  if ("mq" in globals) hostGlobals.__cr_styles_mq = globals.mq;
  if ("vars" in globals) hostGlobals.__cr_vars = globals.vars;
  if ("viewport" in globals) hostGlobals.__cr_viewport = globals.viewport;
  invalidateStyleCache();
  invalidateVarCache();
}

export function loadStyleTable(styles: unknown): void {
  setStyleGlobals({styles});
}

export function setVars(vars: Record<string, string>): void {
  hostGlobals.__cr_vars = vars;
  invalidateVarCache();
}

export function resetStyleGlobals(): void {
  clearHostGlobals("__cr_styles", "__cr_styles_mq", "__cr_vars", "__cr_viewport");
  invalidateStyleCache();
  invalidateVarCache();
}

export function installStyleGlobalsPerTest(globals: CrStyleGlobals = {}): void {
  beforeEach(() => setStyleGlobals(globals));
  afterEach(resetStyleGlobals);
}
