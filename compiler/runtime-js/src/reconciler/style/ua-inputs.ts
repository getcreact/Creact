import {CheckablePart, RangePart} from "../elements/types.js";
import type {CrStyleObject} from "./types.js";
import {CONTROL_PART, ControlColor, FADED_CONTROL, SHOWN_PART} from "./ua-control-parts.js";
import {type CrUaRule, onTag, uaRule} from "./ua-rule.js";

const BOX_CONTROL = {
  display: "flex",
  alignItems: "center",
  justifyContent: "center",
  flexShrink: 0,
  borderWidth: 1,
  borderColor: ControlColor.FieldBorder,
  backgroundColor: "#ffffff",
  cursor: "default",
} as const;

function inputRule(type: string, props: CrStyleObject, state?: string): CrUaRule {
  const selector = `input[type=${type}]`;
  const attrs = [["type", "=", type, "i"]] as const;
  if (state === undefined) return [selector, onTag("input", {attrs}), props];

  return [`${selector}:${state}`, onTag("input", {attrs, state}), props];
}

function pushButton(type: string): CrUaRule {
  return inputRule(type, {
    paddingTop: 1,
    paddingBottom: 1,
    paddingLeft: 6,
    paddingRight: 6,
    borderWidth: 1,
    borderColor: ControlColor.FieldBorder,
    borderRadius: 3,
    backgroundColor: "#efefef",
    color: "#000000",
    textAlign: "center",
    cursor: "default",
  });
}

export default function inputUaRules(): readonly CrUaRule[] {
  return [
    inputRule("hidden", {display: "none"}),

    inputRule("checkbox", {
      ...BOX_CONTROL,
      width: 13,
      height: 13,
      borderRadius: 2,
      marginTop: 3,
      marginRight: 3,
      marginBottom: 3,
      marginLeft: 4,
    }),
    inputRule("checkbox", {backgroundColor: ControlColor.UsedAccent, borderColor: ControlColor.UsedAccent}, "checked"),
    inputRule("checkbox", FADED_CONTROL, "disabled"),
    uaRule(CheckablePart.Checkmark, {
      ...CONTROL_PART,
      display: "none",
      width: 4,
      height: 8,
      marginTop: -2,
      borderRightWidth: 2,
      borderBottomWidth: 2,
      borderColor: ControlColor.UsedAccentText,
      transform: "rotate(45deg)",
    }),
    uaRule(CheckablePart.Checkmark, SHOWN_PART, "checked"),

    inputRule("radio", {
      ...BOX_CONTROL,
      width: 13,
      height: 13,
      borderRadius: "50%",
      marginTop: 3,
      marginRight: 3,
      marginBottom: 0,
      marginLeft: 5,
    }),
    inputRule("radio", {borderColor: ControlColor.UsedAccent}, "checked"),
    inputRule("radio", FADED_CONTROL, "disabled"),
    uaRule(CheckablePart.RadioDot, {
      ...CONTROL_PART,
      display: "none",
      width: 7,
      height: 7,
      borderRadius: "50%",
      backgroundColor: ControlColor.UsedAccent,
    }),
    uaRule(CheckablePart.RadioDot, SHOWN_PART, "checked"),

    inputRule("range", {
      display: "flex",
      flexShrink: 0,
      width: 129,
      height: 16,
      margin: 2,
      cursor: "default",
    }),
    inputRule("range", FADED_CONTROL, "disabled"),
    uaRule(RangePart.Track, {
      ...CONTROL_PART,
      position: "absolute",
      left: 0,
      right: 0,
      top: 6,
      height: 4,
      borderRadius: 2,
      backgroundColor: ControlColor.Track,
    }),
    uaRule(RangePart.Fill, {
      ...CONTROL_PART,
      position: "absolute",
      left: 0,
      top: 6,
      height: 4,
      borderRadius: 2,
      backgroundColor: ControlColor.UsedAccent,
    }),
    uaRule(RangePart.Thumb, {
      ...CONTROL_PART,
      position: "absolute",
      top: 0,
      width: 16,
      height: 16,
      marginLeft: -8,
      borderRadius: "50%",
      backgroundColor: ControlColor.UsedAccent,
    }),

    pushButton("submit"),
    pushButton("reset"),
    pushButton("button"),
  ];
}
