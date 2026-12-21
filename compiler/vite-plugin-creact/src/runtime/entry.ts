import {existsSync} from "node:fs";
import {createRequire} from "node:module";
import path from "node:path";

export const JSX_IMPORT_SOURCE = "@getcreact/creact";

export const JSX_RUNTIME_FILES: ReadonlyMap<string, string> = new Map([
  [`${JSX_IMPORT_SOURCE}/jsx-runtime`, "jsx-runtime.js"],
  [`${JSX_IMPORT_SOURCE}/jsx-dev-runtime`, "jsx-dev-runtime.js"],
]);

export const REACT_DOM_FILES: ReadonlyMap<string, string> = new Map([
  ["react-dom", "react-dom/index.js"],
  ["react-dom/client", "react-dom/client.js"],
  ["react-dom/server", "react-dom/server.js"],
]);

export function tryResolveRuntimeEntry(specifier: string, fromDir: string): string | null {
  try {
    return createRequire(path.join(fromDir, "package.json")).resolve(specifier);
  } catch {
    return null;
  }
}

export function resolveRuntimeEntryOrThrow(specifier: string, fromDir: string): string {
  const resolved = tryResolveRuntimeEntry(specifier, fromDir);
  if (resolved) return resolved;

  throw new Error(
    `[creact] could not resolve the creact runtime ${JSON.stringify(specifier)} from ${fromDir}.\n` +
      `Without it the bundle renders nothing. Fix by either:\n` +
      `  - installing the "@getcreact/creact" package in the app, or\n` +
      `  - setting runtimeJsEntry to an absolute path to compiler/runtime-js/dist/index.js.`,
  );
}

function fileBesideEntry(files: ReadonlyMap<string, string>, runtimeEntry: string, specifier: string): string | null {
  const file = files.get(specifier);
  if (file == null) return null;

  const sibling = path.join(path.dirname(runtimeEntry), file);

  return existsSync(sibling) ? sibling : null;
}

export function jsxRuntimeBesideEntry(runtimeEntry: string, specifier: string): string | null {
  return fileBesideEntry(JSX_RUNTIME_FILES, runtimeEntry, specifier);
}

export function reactDomBesideEntry(runtimeEntry: string, specifier: string): string | null {
  return fileBesideEntry(REACT_DOM_FILES, runtimeEntry, specifier);
}

export function filesBesideEntry(runtimeEntry: string): ReadonlyMap<string, string> {
  const found = new Map<string, string>();
  for (const files of [JSX_RUNTIME_FILES, REACT_DOM_FILES]) {
    for (const specifier of files.keys()) {
      const sibling = fileBesideEntry(files, runtimeEntry, specifier);
      if (sibling != null) found.set(specifier, sibling);
    }
  }

  return found;
}
