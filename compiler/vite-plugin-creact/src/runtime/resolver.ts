import path from "node:path";
import type {ESBuildOptions, Plugin, UserConfig} from "vite";

import type {CrResolvedOptions} from "../types.js";
import {
  filesBesideEntry,
  JSX_IMPORT_SOURCE,
  JSX_RUNTIME_FILES,
  jsxRuntimeBesideEntry,
  REACT_DOM_FILES,
  reactDomBesideEntry,
  resolveRuntimeEntryOrThrow,
  tryResolveRuntimeEntry,
} from "./entry.js";

export const DEDUPE_SPECIFIERS: readonly string[] = ["react", "react/jsx-runtime", "react/jsx-dev-runtime", "react-reconciler"];

export const OPTIMIZE_DEPS_REACT_SPECIFIERS: readonly string[] = [...DEDUPE_SPECIFIERS, "react-reconciler/constants.js"];

const OPTIMIZE_DEPS_EXCLUDED_SPECIFIERS: readonly string[] = [JSX_IMPORT_SOURCE, `${JSX_IMPORT_SOURCE}/web`];

function mergeUnique(existing: readonly string[] | undefined, additions: readonly string[]): string[] {
  const merged = existing ? [...existing] : [];
  for (const specifier of additions) {
    if (!merged.includes(specifier)) merged.push(specifier);
  }

  return merged;
}

function applyDedupe(config: UserConfig): void {
  config.resolve ??= {};
  config.resolve.dedupe = mergeUnique(config.resolve.dedupe, DEDUPE_SPECIFIERS);
}

function applyJsxImportSource(config: UserConfig): string | null {
  const existing = config.esbuild;
  if (existing === false) return null;

  const esbuild: ESBuildOptions = existing ?? {};
  esbuild.jsx ??= "automatic";
  esbuild.jsxImportSource ??= JSX_IMPORT_SOURCE;
  config.esbuild = esbuild;

  return esbuild.jsxImportSource;
}

export function jsxRuntimeSpecifiers(jsxImportSource: string | null, runtimeEntry: string | null): string[] {
  if (jsxImportSource !== JSX_IMPORT_SOURCE) return [];

  const specifiers = [...JSX_RUNTIME_FILES.keys()];
  if (runtimeEntry == null) return specifiers;

  return specifiers.filter((specifier) => jsxRuntimeBesideEntry(runtimeEntry, specifier) != null);
}

export function reactDomSpecifiers(runtimeEntry: string | null): string[] {
  if (runtimeEntry == null) return [];

  return [...REACT_DOM_FILES.keys()].filter((specifier) => reactDomBesideEntry(runtimeEntry, specifier) != null);
}

function applyOptimizeDeps(config: UserConfig, jsxImportSource: string | null, runtimeEntry: string | null): void {
  const include = [...jsxRuntimeSpecifiers(jsxImportSource, runtimeEntry), ...OPTIMIZE_DEPS_REACT_SPECIFIERS];
  const exclude = [...OPTIMIZE_DEPS_EXCLUDED_SPECIFIERS, ...reactDomSpecifiers(runtimeEntry)];
  config.optimizeDeps ??= {};
  config.optimizeDeps.include = mergeUnique(config.optimizeDeps.include, include);
  config.optimizeDeps.exclude = mergeUnique(config.optimizeDeps.exclude, exclude);
}

export function runtimeResolverPlugin(options: CrResolvedOptions, cwd: string): Plugin {
  let runtimeEntry: string | null = null;
  let besideEntry: ReadonlyMap<string, string> = new Map();

  return {
    name: "vite-plugin-creact:runtime-resolver",
    enforce: "pre",

    config(config) {
      applyDedupe(config);
      const jsxImportSource = applyJsxImportSource(config);
      const root = path.resolve(cwd, config.root ?? "");
      applyOptimizeDeps(config, jsxImportSource, tryResolveRuntimeEntry(options.runtimeJsEntry, root));
    },

    configResolved(config) {
      runtimeEntry = resolveRuntimeEntryOrThrow(options.runtimeJsEntry, config.root);
      besideEntry = filesBesideEntry(runtimeEntry);
    },

    resolveId(source) {
      if (runtimeEntry == null) return null;

      if (source === JSX_IMPORT_SOURCE || source === options.runtimeJsEntry) return runtimeEntry;

      return besideEntry.get(source) ?? null;
    },
  };
}
