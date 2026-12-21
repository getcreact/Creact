const SYSTEM_VAR_PREFIX = "--creact-";

const ENV_NAMES = [
  "safe-area-inset-top",
  "safe-area-inset-right",
  "safe-area-inset-bottom",
  "safe-area-inset-left",
  "keyboard-inset-top",
  "keyboard-inset-left",
  "keyboard-inset-width",
  "keyboard-inset-height",
];

const ENV_CALL = String.raw`\benv\(\s*(${ENV_NAMES.join("|")})\s*(?=[,)])`;

const SYSTEM_COLOR_NAMES = ["accentcolortext", "accentcolor", "canvastext", "canvas", "highlighttext", "highlight", "linktext", "graytext", "buttonface", "buttontext"];

const SYSTEM_COLOR_NAME = `(?:${SYSTEM_COLOR_NAMES.join("|")})`;

const COLOR_PROPERTY = String.raw`(?:--[\w-]+|[\w-]*color|background|border(?:-[\w-]+)?|outline|fill|stroke|box-shadow|text-shadow|text-decoration|column-rule|filter)`;

const IN_COLOR_VALUE = String.raw`(?<=(?:^|[{;\s])${COLOR_PROPERTY}\s*:[^;{}]*)`;

const SYSTEM_COLOR = String.raw`(?<![\w.#@$-])(?=${SYSTEM_COLOR_NAME}(?![\w-]))${IN_COLOR_VALUE}(${SYSTEM_COLOR_NAME})(?![\w-])`;

const MAY_HOLD_SYSTEM_VALUE = new RegExp(`env\\(|${SYSTEM_COLOR_NAMES.join("|")}`, "i");

const DOUBLE_QUOTED = String.raw`"(?:[^"\\]|\\.)*"`;

const SINGLE_QUOTED = String.raw`'(?:[^'\\]|\\.)*'`;

const UNTOUCHED = [
  DOUBLE_QUOTED,
  SINGLE_QUOTED,
  String.raw`\/\*[\s\S]*?\*\/`,
  String.raw`\burl\([^)"']*\)`,
  String.raw`\[(?:${DOUBLE_QUOTED}|${SINGLE_QUOTED}|[^\]"'])*\]`,
  String.raw`@keyframes\s[^{;]*`,
  String.raw`(?<![\w-])(?:-webkit-)?animation(?:-name)?\s*:[^;{}]*`,
].join("|");

const SYSTEM_VALUE = new RegExp(`(${UNTOUCHED})|${ENV_CALL}|${SYSTEM_COLOR}`, "gi");

export interface CrSourceEdit {
  at: number;
  removed: number;
  inserted: number;
}

export interface CrRewrite {
  code: string;
  edits: readonly CrSourceEdit[];
}

const NO_EDITS: readonly CrSourceEdit[] = [];

function envVarOpening(envName: string): string {
  return `var(${SYSTEM_VAR_PREFIX}env-${envName.toLowerCase()}`;
}

function systemColorVar(colorName: string): string {
  return `var(${SYSTEM_VAR_PREFIX}sys-${colorName.toLowerCase()})`;
}

export function rewriteSystemValues(source: string): CrRewrite {
  if (!MAY_HOLD_SYSTEM_VALUE.test(source)) return {code: source, edits: NO_EDITS};

  const edits: CrSourceEdit[] = [];
  let shift = 0;
  const code = source.replace(SYSTEM_VALUE, (match: string, untouched: string | undefined, envName: string | undefined, colorName: string | undefined, offset: number) => {
    if (untouched !== undefined) return match;

    const replacement = envName === undefined ? systemColorVar(colorName ?? match) : envVarOpening(envName);
    edits.push({at: offset + shift, removed: match.length, inserted: replacement.length});
    shift += replacement.length - match.length;

    return replacement;
  });

  return {code, edits};
}

export function originalOffset(edits: readonly CrSourceEdit[], offset: number): number {
  let shift = 0;
  for (const edit of edits) {
    if (offset < edit.at) break;

    if (offset < edit.at + edit.inserted) {
      return edit.at - shift + Math.min(offset - edit.at, edit.removed);
    }

    shift += edit.inserted - edit.removed;
  }

  return offset - shift;
}

export function isSystemVar(name: string): boolean {
  return name.startsWith(SYSTEM_VAR_PREFIX);
}
