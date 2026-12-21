import type {CrPrimitiveType} from "../types.js";
import {PRIMITIVE_TYPE_NAMES} from "../wire/opcodes.js";

const BOX_TAGS =
  "div section main article aside header footer nav ul ol li fieldset form table tr td th " +
  "thead tbody tfoot dl dt dd a label button figure figcaption hr br select optgroup " +
  "datalist output progress meter details summary dialog menu video audio source track " +
  "iframe object embed canvas";

const TEXT_TAGS = "span p small strong em b i u s mark code kbd pre blockquote caption legend cite abbr q time h1 h2 h3 h4 h5 h6 option";

function tagsOf(tags: string, primitive: CrPrimitiveType): Record<string, CrPrimitiveType> {
  return Object.fromEntries(tags.split(" ").map((tag) => [tag, primitive]));
}

export const HTML_TAG_PRIMITIVES: Readonly<Record<string, CrPrimitiveType>> = {
  ...tagsOf(BOX_TAGS, "box"),
  ...tagsOf(TEXT_TAGS, "text"),
  img: "image",
  picture: "image",
  input: "textinput",
  textarea: "textinput",
};

export const PRIMITIVE_TYPES: ReadonlySet<string> = new Set(PRIMITIVE_TYPE_NAMES);

export const FORM_CONTROL_TAGS: ReadonlySet<string> = new Set(["input", "select", "textarea", "button"]);

const BOX_INPUT_TYPES: ReadonlySet<string> = new Set(["checkbox", "radio", "range", "hidden"]);

const BUTTON_INPUT_TYPES: ReadonlySet<string> = new Set(["button", "submit", "reset", "image"]);

export function inputTypeOf(props: Readonly<Record<string, unknown>>): string {
  const type = props.type;

  return typeof type === "string" ? type.toLowerCase() : "text";
}

export function isCheckable(props: Readonly<Record<string, unknown>>): boolean {
  const type = inputTypeOf(props);

  return type === "checkbox" || type === "radio";
}

export function isButtonInput(props: Readonly<Record<string, unknown>>): boolean {
  return BUTTON_INPUT_TYPES.has(inputTypeOf(props));
}

export function primitiveForTag(tag: string, props: Readonly<Record<string, unknown>>, fallback: CrPrimitiveType): CrPrimitiveType {
  if (tag !== "input") return HTML_TAG_PRIMITIVES[tag] ?? fallback;

  if (BOX_INPUT_TYPES.has(inputTypeOf(props))) return "box";

  return isButtonInput(props) ? "text" : "textinput";
}
