import {clearClassStyles} from "./class-names.js";
import {clearContextMatcher} from "./context-matcher.js";
import {clearScopedLayers} from "./element-style.js";
import {clearVarScopes} from "./var-scope.js";
import {clearVarUsage} from "./var-usage.js";
import {clearInlineStyles} from "./inline-style.js";
import {clearActiveMediaTables, clearMediaTables} from "./media-tables.js";
import {clearStyleTables} from "./style-tables.js";
import {type CrStyleChangeListener, StyleChange} from "./types.js";
import {clearVariantFlags} from "./variants.js";
import {clearVars} from "./vars.js";

const CACHES_CLEARED_BY: Record<StyleChange, readonly (() => void)[]> = {
  [StyleChange.Tables]: [
    clearStyleTables,
    clearMediaTables,
    clearActiveMediaTables,
    clearVars,
    clearClassStyles,
    clearInlineStyles,
    clearVariantFlags,
    clearContextMatcher,
    clearScopedLayers,
    clearVarUsage,
    clearVarScopes,
  ],
  [StyleChange.Viewport]: [clearActiveMediaTables, clearClassStyles, clearInlineStyles, clearScopedLayers],
  [StyleChange.Vars]: [clearVars, clearClassStyles, clearInlineStyles, clearScopedLayers],
};

const listeners = new Set<CrStyleChangeListener>();

function invalidateStyles(change: StyleChange): void {
  for (const clear of CACHES_CLEARED_BY[change]) clear();
}

function announceStyleChange(change: StyleChange): void {
  invalidateStyles(change);
  for (const listener of Array.from(listeners)) {
    try {
      listener(change);
    } catch (err) {
      console.error(`creact: a ${change} change listener threw`, err);
    }
  }
}

export function subscribeStyleChanges(listener: CrStyleChangeListener): () => void {
  listeners.add(listener);

  return () => {
    listeners.delete(listener);
  };
}

export function invalidateStyleCache(): void {
  invalidateStyles(StyleChange.Tables);
}

export function invalidateVarCache(): void {
  invalidateStyles(StyleChange.Vars);
}

export function subscribeVars(listener: () => void): () => void {
  return subscribeStyleChanges((change) => {
    if (change === StyleChange.Vars || change === StyleChange.Tables) listener();
  });
}

globalThis.__cr_onTablesChanged = () => announceStyleChange(StyleChange.Tables);
globalThis.__cr_onVarsChanged = () => announceStyleChange(StyleChange.Vars);
globalThis.__cr_invalidateViewport = () => announceStyleChange(StyleChange.Viewport);
