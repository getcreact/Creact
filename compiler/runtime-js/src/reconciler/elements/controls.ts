import type {CrInstance} from "../instance-types.js";
import {checkableEvent, checkedProps, syncCheckParts} from "./checkable.js";
import {reactPropsOf} from "./element-record.js";
import {focusable} from "./element-props.js";
import {numberEvent} from "./number-input.js";
import {releaseParts} from "./parts.js";
import {rangeEvent, syncRangeParts} from "./range.js";
import {registerElementBehavior} from "./registry.js";
import {inputTypeOf} from "./tags.js";
import type {CrElementBehavior, CrElementState, CrProps, CrRoutedEvent} from "./types.js";

const INPUT_MODE_FOR_TYPE: Readonly<Record<string, string>> = {
  number: "decimal",
  email: "email",
  tel: "tel",
  url: "url",
  search: "search",
};

function buttonLabel(type: string, props: CrProps): string {
  if (props.value != null) return String(props.value);

  return type === "reset" ? "Reset" : type === "submit" ? "Submit" : "";
}

function withInputMode(type: string, props: CrProps): CrProps {
  const inputMode = INPUT_MODE_FOR_TYPE[type];

  return inputMode && props.inputMode === undefined ? {...props, inputMode} : props;
}

function inputProps(props: CrProps, state: CrElementState): CrProps {
  const type = inputTypeOf(props);
  switch (type) {
    case "checkbox":
    case "radio":
      return checkedProps(props, state);
    case "range":
      return focusable(props);
    case "submit":
    case "reset":
    case "button":
    case "image":
      return {...props, role: props.role ?? "button", children: buttonLabel(type, props)};
    default:
      return withInputMode(type, props);
  }
}

function syncInputParts(node: CrInstance): void {
  const type = inputTypeOf(reactPropsOf(node));
  if (type === "checkbox" || type === "radio") syncCheckParts(node);
  else if (type === "range") syncRangeParts(node);
}

function inputEvent(node: CrInstance, event: CrRoutedEvent, prevented: boolean): boolean {
  switch (inputTypeOf(reactPropsOf(node))) {
    case "range":
      return rangeEvent(node, event, prevented);
    case "number":
      return numberEvent(node, event, prevented);
    case "checkbox":
    case "radio":
      return checkableEvent(node, event, prevented);
    default:
      return false;
  }
}

const inputBehavior: CrElementBehavior = {
  props: inputProps,
  mounted: syncInputParts,
  updated: syncInputParts,
  released: releaseParts,
  event: inputEvent,
};

export default function installInputControls(): void {
  registerElementBehavior("input", inputBehavior);
}
