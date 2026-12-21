import {deviceScaleOf, getViewport} from "../reconciler/style/viewport.js";
import {defineTag} from "./webidl/define.js";

function defineGetter(globals: object, name: string, get: () => unknown): void {
  if (name in globals) return;

  const set = (value: unknown): void => {
    Object.defineProperty(globals, name, {value, writable: true, configurable: true, enumerable: true});
  };
  Object.defineProperty(globals, name, {get, set, configurable: true, enumerable: true});
}

function orientationType(): string {
  const {width, height} = getViewport();

  return height >= width ? "portrait-primary" : "landscape-primary";
}

export class CrScreen {
  readonly orientation = Object.freeze(
    Object.defineProperties(
      {},
      {
        type: {get: orientationType, enumerable: true},
        angle: {value: 0, enumerable: true},
      },
    ),
  ) as {readonly type: string; readonly angle: number};

  get width(): number {
    return viewportWidth();
  }

  get height(): number {
    return viewportHeight();
  }

  get availWidth(): number {
    return viewportWidth();
  }

  get availHeight(): number {
    return viewportHeight();
  }

  get colorDepth(): number {
    return 24;
  }

  get pixelDepth(): number {
    return 24;
  }
}

defineTag(CrScreen.prototype, "Screen");

function viewportWidth(): number {
  return getViewport().width;
}

function viewportHeight(): number {
  return getViewport().height;
}

function zero(): number {
  return 0;
}

function deviceScale(): number {
  return deviceScaleOf(getViewport());
}

const WINDOW_GETTERS: ReadonlyArray<readonly [string, () => number]> = [
  ["innerWidth", viewportWidth],
  ["innerHeight", viewportHeight],
  ["outerWidth", viewportWidth],
  ["outerHeight", viewportHeight],
  ["devicePixelRatio", deviceScale],
  ["screenX", zero],
  ["screenY", zero],
  ["screenLeft", zero],
  ["screenTop", zero],
  ["scrollX", zero],
  ["scrollY", zero],
  ["pageXOffset", zero],
  ["pageYOffset", zero],
];

export function installViewport(globals: object): void {
  for (const [name, get] of WINDOW_GETTERS) defineGetter(globals, name, get);
  const target = globals as Record<string, unknown>;
  if (target.screen === undefined) target.screen = new CrScreen();
}
