import {tagOf} from "./element-tag.js";
import {isTextInputType} from "./input-types.js";
import {propsOf, selfOf} from "./match-subject.js";
import type {CrMatchNode, CrProps} from "./types.js";

const DISABLEABLE_TAGS: ReadonlySet<string> = new Set(["button", "input", "select", "textarea", "optgroup", "option", "fieldset"]);

const FIELD_TAGS: ReadonlySet<string> = new Set(["input", "select", "textarea"]);

const LINK_TAGS: ReadonlySet<string> = new Set(["a", "area"]);

const OPENABLE_TAGS: ReadonlySet<string> = new Set(["details", "dialog"]);

function truthy(value: unknown): boolean {
  return value !== undefined && value !== null && value !== false;
}

function isTextField(n: CrMatchNode): boolean {
  const tag = tagOf(n);
  if (tag === "textarea") return true;

  if (tag === "input") return isTextInputType(propsOf(n).type);

  return tag === undefined && n.type === "textinput";
}

function canDisable(n: CrMatchNode): boolean {
  const tag = tagOf(n);
  if (tag !== undefined) return DISABLEABLE_TAGS.has(tag);

  return n.type === "textinput" || propsOf(n).disabled !== undefined;
}

function isFormField(n: CrMatchNode): boolean {
  const tag = tagOf(n);

  return tag !== undefined ? FIELD_TAGS.has(tag) : n.type === "textinput";
}

function isBlank(value: unknown): boolean {
  if (value === undefined || value === null || value === false || value === true) return true;

  if (Array.isArray(value)) return value.every(isBlank);

  return String(value).length === 0;
}

function fieldValue(props: CrProps): unknown {
  return props.value ?? props.defaultValue ?? props.children;
}

function isReadWrite(n: CrMatchNode): boolean {
  const props = propsOf(n);
  if (truthy(props.contentEditable) && props.contentEditable !== "false") return true;

  return isTextField(n) && !truthy(props.readOnly) && !truthy(props.disabled);
}

function validityMatches(n: CrMatchNode, state: string): boolean {
  const marker = selfOf(n).validity;

  return marker === state || marker === `user-${state}`;
}

export default function stateMatches(n: CrMatchNode, state: string): boolean {
  const variants = n.variantState;
  const props = propsOf(n);
  switch (state) {
    case "hover":
    case "active":
    case "focus":
      return variants[state] === true;
    case "focus-visible":
      return variants.focusVisible === true;
    case "focus-within":
      return variants.focusWithin === true || variants.focus === true;
    case "disabled":
      return canDisable(n) && truthy(props.disabled);
    case "enabled":
      return canDisable(n) && !truthy(props.disabled);
    case "checked":
      return truthy(props.checked) || (tagOf(n) === "option" && truthy(props.selected));
    case "indeterminate":
      return truthy(props.indeterminate);
    case "read-write":
      return isReadWrite(n);
    case "read-only":
      return n.isRoot !== true && !isReadWrite(n);
    case "required":
      return isFormField(n) && truthy(props.required);
    case "optional":
      return isFormField(n) && !truthy(props.required);
    case "placeholder-shown":
      return isTextField(n) && !isBlank(props.placeholder) && isBlank(fieldValue(props));
    case "link":
    case "any-link":
      return LINK_TAGS.has(tagOf(n) ?? "") && props.href != null;
    case "open":
      return truthy(props.open);
    case "closed":
      return OPENABLE_TAGS.has(tagOf(n) ?? "") && !truthy(props.open);
    case "valid":
    case "invalid":
    case "user-valid":
    case "user-invalid":
      return validityMatches(n, state);
    default:
      return false;
  }
}
