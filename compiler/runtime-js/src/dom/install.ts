import {setEventTargetResolver} from "../reconciler/event-target.js";
import {setPublicInstances} from "../reconciler/public-instance.js";
import {installDocument} from "./document.js";
import {elementFor, elementForHandle, nodeOf} from "./element.js";
import {CrIntersectionObserver} from "./observers/intersection-observer.js";
import {CrMutationObserver} from "./observers/mutation-observer.js";
import {CrResizeObserver} from "./observers/resize-observer.js";

export function installDomGlobals(globals: Record<string, unknown> = globalThis as Record<string, unknown>): void {
  if (!globals.window) return;

  installDocument(globals);
  globals.ResizeObserver ??= CrResizeObserver;
  globals.IntersectionObserver ??= CrIntersectionObserver;
  globals.MutationObserver ??= CrMutationObserver;
}

export function installDom(): void {
  installDomGlobals();
  setEventTargetResolver(elementForHandle);
  setPublicInstances({forNode: elementFor, nodeOf});
}
