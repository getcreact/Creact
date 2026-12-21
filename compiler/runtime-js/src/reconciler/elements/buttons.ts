import type {CrInstance} from "../instance-types.js";
import {elementTag, reactPropsOf} from "./element-record.js";
import {inputTypeOf} from "./tags.js";

type CrButtonType = "submit" | "reset" | "button";

const BUTTON_TYPES: ReadonlySet<string> = new Set(["submit", "reset", "button"]);

function buttonElementType(props: Readonly<Record<string, unknown>>): CrButtonType {
  const type = String(props.type ?? "").toLowerCase();

  return BUTTON_TYPES.has(type) ? (type as CrButtonType) : "submit";
}

function inputButtonType(props: Readonly<Record<string, unknown>>): CrButtonType | null {
  const type = inputTypeOf(props);
  if (type === "image") return "submit";

  return BUTTON_TYPES.has(type) ? (type as CrButtonType) : null;
}

function buttonTypeOf(node: CrInstance): CrButtonType | null {
  const tag = elementTag(node);
  if (tag === "button") return buttonElementType(reactPropsOf(node));

  return tag === "input" ? inputButtonType(reactPropsOf(node)) : null;
}

export function isSubmitButton(node: CrInstance): boolean {
  return buttonTypeOf(node) === "submit";
}

export function isResetButton(node: CrInstance): boolean {
  return buttonTypeOf(node) === "reset";
}
