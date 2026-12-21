import {DialogPart, TooltipPart} from "../elements/types.js";
import type {CrCompoundTest} from "./types.js";
import {type CrUaRule, onTag, uaRule} from "./ua-rule.js";

const DARK: CrCompoundTest = {attrs: [["data-cr-scheme", "=", "dark"]]};

const DIALOG_INSET = "calc(100% - 38px)";

export function dialogUaRules(): readonly CrUaRule[] {
  return [
    uaRule("dialog", {
      position: "absolute",
      left: "50%",
      translate: "-50% 0",
      borderWidth: 3,
      borderColor: "#000000",
      paddingTop: 16,
      paddingRight: 16,
      paddingBottom: 16,
      paddingLeft: 16,
      backgroundColor: "#ffffff",
      color: "#000000",
    }),
    ["dialog:not([open])", onTag("dialog", {state: "closed"}), {display: "none"}],
    [
      "dialog:modal",
      onTag("dialog", {attrs: [["__crModal"]]}),
      {
        position: "fixed",
        top: "50%",
        translate: "-50% -50%",
        maxWidth: DIALOG_INSET,
        maxHeight: DIALOG_INSET,
        overflow: "auto",
      },
    ],
    uaRule(DialogPart.Backdrop, {
      position: "absolute",
      left: 0,
      top: 0,
      right: 0,
      bottom: 0,
      backgroundColor: "rgba(0, 0, 0, 0.1)",
    }),
  ];
}

export function detailsUaRules(): readonly CrUaRule[] {
  return [uaRule("summary", {cursor: "default"})];
}

export function tooltipUaRules(): readonly CrUaRule[] {
  return [
    uaRule(TooltipPart.Box, {
      position: "absolute",
      maxWidth: 400,
      paddingTop: 3,
      paddingRight: 7,
      paddingBottom: 4,
      paddingLeft: 7,
      borderWidth: 1,
      borderColor: "#cccccc",
      borderRadius: 4,
      backgroundColor: "#ffffff",
      boxShadow: "0 2px 6px rgba(0, 0, 0, 0.2)",
      pointerEvents: "none",
    }),
    [`${TooltipPart.Box}[dark]`, onTag(TooltipPart.Box, DARK), {backgroundColor: "#2b2b2b", borderColor: "#454545"}],
    uaRule(TooltipPart.Text, {
      fontSize: 12,
      color: "#1a1a1a",
      whiteSpace: "normal",
      pointerEvents: "none",
    }),
    [`${TooltipPart.Text}[dark]`, onTag(TooltipPart.Text, DARK), {color: "#f2f2f2"}],
  ];
}
