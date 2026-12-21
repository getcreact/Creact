import path from "node:path";

import type {CrGlobalsOptions} from "./types.js";

export const ON_DEMAND_USES = {
  listeners: /\b(?:addEventListener|removeEventListener|dispatchEvent|document)\b/,
  console: /\bconsole\b/,
  performance: /\bPerformance(?:Entry|Mark|Measure)\b|(?<!\btypeof\s+)\bperformance\b(?!\s*\.\s*now\b)/,
  domexception: /\bDOMException\b/,
  eventtarget: /\b(?:EventTarget|Event|CustomEvent)\b/,
  reporterror: /\b(?:reportError|ErrorEvent|onerror)\b|\baddEventListener\b(?!\s*\(\s*["'](?!error["'])[\w-]+["'])/,
  abort: /\bAbort(?:Controller|Signal)\b/,
  encoding: /\bText(?:En|De)coder\b/,
  base64: /\b(?:atob|btoa)\b/,
  blob: /\b(?:Blob|File)\b/,
  structuredclone: /\bstructuredClone\b/,
  url: /\bURL(?:SearchParams)?\b/,
  crypto: /\b[Cc]rypto\b/,
  storage: /\b(?:localStorage|sessionStorage|Storage)\b/,
  navigator: /\b[Nn]avigator\b/,
  viewport: /\b(?:inner|outer)(?:Width|Height)\b|\b(?:devicePixelRatio|screen(?:X|Y|Left|Top)?|scroll[XY]|page[XY]Offset)\b/,
  media: /\b(?:matchMedia|MediaQueryList(?:Event)?)\b/,
  open: /(?<![.\w$])open\s*\(|\b(?:window|globalThis|self|top|parent|frames)\s*(?:\?\.|\.)\s*open\b|\bopen\b[^;=]*=\s*(?:window|globalThis|self)\b/,
  formdata: /\bFormData\b|<form\b|["'`]form["'`]/,
  intl: /\bIntl\b|\btoLocale(?:String|DateString|TimeString|UpperCase|LowerCase)\b|\blocaleCompare\b/,
  timezones: /\btimeZone\b/,
  fetch: /\b(?:fetch|Headers|Request|Response)\b/,
  websocket: /\b(?:WebSocket|MessageEvent|CloseEvent)\b/,
} as const satisfies Readonly<Record<string, RegExp>>;

export type CrOnDemandGlobal = keyof typeof ON_DEMAND_USES;

export const ON_DEMAND_GLOBALS = Object.keys(ON_DEMAND_USES) as readonly CrOnDemandGlobal[];

export const DEVELOPMENT_GLOBALS: readonly CrOnDemandGlobal[] = ["console"];

export const UNTRACEABLE_USE = /\b(?:globalThis|window|self|global)\s*(?:\?\.)?\s*\[(?!\s*["'`][\w$]+["'`]\s*\])|\beval\s*\(|\bFunction\s*\(/;

export function isOnDemandGlobal(name: string): name is CrOnDemandGlobal {
  return Object.hasOwn(ON_DEMAND_USES, name);
}

export function globalsSetupPath(runtimeEntry: string): string {
  return path.join(path.dirname(path.resolve(runtimeEntry)), "globals", "setup.js");
}

export function validateGlobalsOptions(options: CrGlobalsOptions): void {
  for (const name of [...(options.include ?? []), ...(options.exclude ?? [])]) {
    if (!isOnDemandGlobal(name)) {
      throw new Error(`[creact] globals lists "${name}". Allowed: ${ON_DEMAND_GLOBALS.join(", ")}`);
    }
  }
}
