import type {CrStyleTable} from "../../reconciler/style/types.js";
import type {CrKeyframesTable} from "../css/keyframes.js";
import type {WebEngine} from "../engine/engine.js";
import type {WebInput} from "../input/input.js";
import type {CrLayoutMode, CrModuleName} from "../modules.js";
import type {WebNative} from "../native.js";
import type {CrDomElement} from "../types.js";

export type CrScaleMode = number | "fit";

export type CrVarsTable = Record<string, string>;

export type CrMediaQueryTable = Record<string, CrStyleTable>;

export interface CrStyleTables {
  readonly styles: CrStyleTable;
  readonly vars: CrVarsTable;
  readonly mq: CrMediaQueryTable;
  readonly keyframes: CrKeyframesTable;
}

export interface CrWebScreenOption {
  readonly id: number;
  readonly label: string;
}

export interface CrWebFontFace {
  readonly family: string;
  readonly url: string;
  readonly weight?: number | string;
  readonly style?: string;
}

export interface CrPreference<T> {
  readonly param: string;
  readonly storageKey: string;

  parse(raw: string | null): T | null;
}

export interface CrHostSettings {
  readonly fillViewport: boolean;
  readonly width: number;
  readonly height: number;
  readonly clearColor: string;
  readonly toggleKey: string;
  readonly debugPanelPref: CrPreference<boolean>;
  readonly scalePref: CrPreference<CrScaleMode>;
  readonly layoutMode: CrLayoutMode;
}

export interface CrHostDrivers {
  readonly engine: WebEngine;
  readonly input: WebInput;
  readonly native: WebNative;
}

export interface CrWebHostOptions {
  mount?: CrDomElement;
  width?: number;
  height?: number;
  clearColor?: string;
  assetsBase?: string;
  stylesUrl?: string | null;
  varsUrl?: string | null;
  mqUrl?: string | null;
  keyframesUrl?: string | null;
  styles?: CrStyleTable;
  vars?: CrVarsTable;
  mq?: CrMediaQueryTable;
  keyframes?: CrKeyframesTable;
  fonts?: readonly CrWebFontFace[];
  defaultFontFamily?: string;
  screens?: readonly CrWebScreenOption[];
  screenEventType?: string;
  title?: string;
  showDebugPanel?: boolean;
  debugPanelToggleKey?: string;
  storagePrefix?: string;
  modules?: readonly CrModuleName[];
}

export interface CrWebHost {
  readonly stage: CrDomElement;

  pushEvent(event: unknown): void;

  log(line: string): void;

  setScale(scale: CrScaleMode): void;

  getScale(): CrScaleMode;

  setDebugPanel(visible: boolean): void;

  toggleDebugPanel(): boolean;

  isDebugPanelVisible(): boolean;

  dispose(): void;
}
