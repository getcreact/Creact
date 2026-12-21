const EVERY_ELEMENT_PROPS: readonly string[] = ["hidden", "autoFocus", "title", "id", "name"];

export const ELEMENT_PROPS: Readonly<Record<string, readonly string[]>> = {
  "*": EVERY_ELEMENT_PROPS,
  form: ["action", "noValidate", "onSubmit", "onReset", "method", "encType", "target"],
  button: ["type", "form", "formAction", "formMethod", "formNoValidate", "value", "name"],
  input: [
    "type",
    "value",
    "defaultValue",
    "checked",
    "defaultChecked",
    "indeterminate",
    "required",
    "min",
    "max",
    "step",
    "form",
    "formAction",
    "formMethod",
    "formNoValidate",
    "inputMode",
    "maxLength",
    "minLength",
    "pattern",
    "multiple",
    "readOnly",
  ],
  textarea: ["value", "defaultValue", "required", "form", "maxLength", "minLength", "rows", "cols", "wrap", "readOnly"],
  select: ["value", "defaultValue", "multiple", "size", "required", "form"],
  option: ["value", "label", "selected", "disabled"],
  optgroup: ["label", "disabled"],
  label: ["htmlFor"],
  a: ["href", "target", "rel", "replace", "download"],
  img: ["src", "alt", "onLoad", "onError"],
  progress: ["value", "max"],
  meter: ["value", "min", "max", "low", "high", "optimum"],
  fieldset: ["disabled"],
};

export function isElementProp(tag: string | undefined, prop: string): boolean {
  if (EVERY_ELEMENT_PROPS.includes(prop)) return true;

  return tag !== undefined && (ELEMENT_PROPS[tag]?.includes(prop) ?? false);
}
