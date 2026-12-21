import type {CrDomDocument, CrDomWindow} from "./types.js";

export function getDocument(): CrDomDocument {
  const document = (globalThis as {document?: CrDomDocument}).document;
  if (!document) {
    throw new Error("creact/web: no DOM document available in this environment");
  }

  return document;
}

export function getWindow(): CrDomWindow {
  const window = globalThis as unknown as Partial<CrDomWindow>;
  if (window.document === undefined) {
    throw new Error("creact/web: no DOM window available in this environment");
  }

  return window as CrDomWindow;
}
