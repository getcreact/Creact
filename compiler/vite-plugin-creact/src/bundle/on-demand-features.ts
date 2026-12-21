import type {CrFeaturesOptions} from "./types.js";

const NOT_A_CLASS_NAME = /(?<!\bclassName\s*[=:]\s*\{?\s*["'`][^"'`]*)/.source;

const DEFAULT_STYLED_WORD = /\b(?:h[1-6]|strong|em|cite|code|kbd|pre|small|mark|hr)\b/.source;

const DEFAULT_STYLED_LETTER = /<[abisu]\b|["'`][abisuh]["'`]|\bh\$\{/.source;

const DEFAULT_STYLED_TAG = new RegExp(`${NOT_A_CLASS_NAME}${DEFAULT_STYLED_WORD}|${DEFAULT_STYLED_LETTER}`);

export const SYSTEM_VALUE = /--creact-(?:sys|env)-/;

export const FEATURE_USES = {
  handlers: /\bon[A-Z]\w*\b|\b(?:addEventListener|dispatchEvent)\b/,
  dom: /\b(?:ref|target|currentTarget|relatedTarget|srcElement|composedPath|submitter|document|\w+Observer|CrElement|isCrElement|elementForHandle|creactDocument)\b/,
  forms: /\b(?:form|input|textarea|button|select)\b/,
  controls: /\binput\b/,
  select: /\b(?:select|option|optgroup)\b/,
  meters: /\b(?:progress|meter)\b/,
  links: /\bhref\b/,
  labels: /\b(?:label|htmlFor)\b/,
  dialog: /\b(?:dialog|showModal)\b/,
  details: /\b(?:details|summary)\b/,
  tooltips: /\btitle\b/,
  selectors: DEFAULT_STYLED_TAG,
  systemvalues: SYSTEM_VALUE,
  svg: /\bsvg\b/,
} as const satisfies Readonly<Record<string, RegExp>>;

export const STYLE_FEATURES = ["mediaqueries", "selectors", "systemvalues", "rootstyles"] as const;

type CrScannedFeature = keyof typeof FEATURE_USES;

export type CrFeature = CrScannedFeature | (typeof STYLE_FEATURES)[number];

export const SCANNED_FEATURES = Object.keys(FEATURE_USES) as readonly CrScannedFeature[];

export const FEATURES: readonly CrFeature[] = [...new Set<CrFeature>([...SCANNED_FEATURES, ...STYLE_FEATURES])];

export function validateFeaturesOptions(options: CrFeaturesOptions): void {
  for (const name of [...(options.include ?? []), ...(options.exclude ?? [])]) {
    if (!FEATURES.includes(name)) {
      throw new Error(`[creact] features lists "${name}". Allowed: ${FEATURES.join(", ")}`);
    }
  }
}

const REACT_PACKAGE_RE = /\/node_modules\/(?:react|react-reconciler|scheduler)\/|\/\.vite\/deps\/(?:react|react-reconciler|scheduler)[._]/;

export function isReactPackageSource(file: string): boolean {
  return REACT_PACKAGE_RE.test(file.replaceAll("\\", "/"));
}
