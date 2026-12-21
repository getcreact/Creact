import type {CrMatchNode, CrProps} from "./types.js";

const NO_PROPS: CrProps = Object.freeze({});

const ATTR_ALIASES: Readonly<Record<string, string>> = {
  class: "className",
  for: "htmlFor",
  readonly: "readOnly",
  tabindex: "tabIndex",
  maxlength: "maxLength",
  minlength: "minLength",
  contenteditable: "contentEditable",
  autofocus: "autoFocus",
  autocomplete: "autoComplete",
  spellcheck: "spellCheck",
  colspan: "colSpan",
  rowspan: "rowSpan",
  inputmode: "inputMode",
  enterkeyhint: "enterKeyHint",
  accesskey: "accessKey",
  crossorigin: "crossOrigin",
  src: "asset",
};

const ENUMERATED_ATTRS: ReadonlySet<string> = new Set(["draggable", "spellcheck", "contenteditable"]);

function serializeAttr(name: string, value: unknown): string | null {
  if (value === undefined || value === null || typeof value === "function") return null;

  if (typeof value === "string") return value;

  if (typeof value === "number") return String(value);

  if (Array.isArray(value)) return value.filter(Boolean).join(" ");

  if (typeof value !== "boolean") return null;

  const spelled = name.startsWith("data-") || name.startsWith("aria-") || ENUMERATED_ATTRS.has(name);
  if (spelled) return String(value);

  return value ? "" : null;
}

export function attrValueOfProps(props: CrProps, name: string): string | null {
  const alias = ATTR_ALIASES[name];
  const raw = name in props ? props[name] : alias !== undefined ? props[alias] : undefined;

  return serializeAttr(name, raw);
}

export function attrValue(n: CrMatchNode, name: string): string | null {
  return attrValueOfProps(n.rawProps ?? NO_PROPS, name);
}
