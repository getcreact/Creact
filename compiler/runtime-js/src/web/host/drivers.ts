import {WebEngine} from "../engine/engine.js";
import {WebInput} from "../input/input.js";
import type {CrLayoutMode} from "../modules.js";
import {WebNative} from "../native.js";
import type {CrDomDocument, CrDomElement, CrDomWindow} from "../types.js";
import type {CrHostDrivers} from "./types.js";

interface CrDriverOptions {
  readonly document: CrDomDocument;
  readonly window: CrDomWindow;
  readonly stage: CrDomElement;
  readonly assetsBase: string;
  readonly layoutMode: CrLayoutMode;
  readonly getScale: () => number;
  readonly log: (line: string) => void;
}

export default function createDrivers(options: CrDriverOptions): CrHostDrivers {
  const {document, window, stage, getScale, log} = options;
  const engine = new WebEngine({document, stage, assetsBase: options.assetsBase, layoutMode: options.layoutMode});
  const input = new WebInput({document, window, engine, stage, getScale});
  const native = new WebNative({
    engine,
    input,
    getScale,
    onDispatch: (json) => log(`[bridge] dispatch: ${json}`),
    onQuery: (name, payload) => {
      log(`[bridge] query: ${name} ${payload}`);

      return {};
    },
  });

  return {engine, input, native};
}
