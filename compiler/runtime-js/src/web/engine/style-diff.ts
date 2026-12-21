import type {CrDeclarations, CrDomElement} from "../types.js";

const CSS_SHORTHANDS: ReadonlySet<string> = new Set([
  "animation",
  "border",
  "border-bottom",
  "border-color",
  "border-image",
  "border-left",
  "border-radius",
  "border-right",
  "border-style",
  "border-top",
  "border-width",
  "flex",
  "flex-flow",
  "font",
  "gap",
  "grid-area",
  "inset",
  "list-style",
  "margin",
  "mask",
  "outline",
  "overflow",
  "padding",
  "place-content",
  "place-items",
  "place-self",
  "text-decoration",
  "transition",
]);

function shorthandChanged(previous: CrDeclarations, next: CrDeclarations): boolean {
  for (const key in next) {
    if (CSS_SHORTHANDS.has(key) && previous[key] !== next[key]) return true;
  }

  return false;
}

function anyRemoved(previous: CrDeclarations, next: CrDeclarations): boolean {
  for (const key in previous) {
    if (next[key] === undefined) return true;
  }

  return false;
}

function rewriteAll(element: CrDomElement, previous: CrDeclarations, next: CrDeclarations): void {
  for (const key in previous) element.style.removeProperty(key);
  for (const key in next) element.style.setProperty(key, next[key]);
}

export default function applyStyleDiff(element: CrDomElement, previous: CrDeclarations, next: CrDeclarations): void {
  if (anyRemoved(previous, next) || shorthandChanged(previous, next)) {
    rewriteAll(element, previous, next);

    return;
  }

  for (const key in next) {
    if (previous[key] !== next[key]) element.style.setProperty(key, next[key]);
  }
}
