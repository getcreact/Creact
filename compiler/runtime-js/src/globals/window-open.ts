import {CrDOMException} from "./dom-exception.js";
import {platformShim} from "./platform-shim.js";
import {CrURL} from "./url.js";
import {executing} from "./webidl/args.js";
import {installMissing} from "./webidl/define.js";
import {locationHref} from "./webidl/location.js";

let warnedOpen = false;

function warnOpenOnce(message: string): void {
  if (!warnedOpen) console.warn(message);
  warnedOpen = true;
}

function resolvedHref(url: string): string {
  try {
    return new CrURL(url, locationHref()).href;
  } catch {
    throw new CrDOMException(`${executing("open", "Window")}: Unable to open a window with invalid URL '${url}'.`, "SyntaxError");
  }
}

export function crOpen(url?: unknown, _target?: unknown, _features?: unknown): null {
  const text = url === undefined ? "" : String(url);
  if (text === "") return null;

  const href = resolvedHref(text);

  const shim = platformShim();
  if (!shim) {
    warnOpenOnce("window.open: the host has no open-URL sink; nothing was opened");

    return null;
  }

  if (!shim.openUrl(href)) {
    warnOpenOnce(`window.open: the host did not open ${href} (no open-URL sink, or it refused)`);
  }

  return null;
}

export function installWindowOpen(globals: object): void {
  installMissing(globals, {open: crOpen});
}
