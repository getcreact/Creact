import {ListboxPart, SelectLabelPart, SelectPopupPart} from "../elements/types.js";
import {CONTROL_PART, ControlColor, FADED_CONTROL} from "./ua-control-parts.js";
import {attrRule, type CrUaRule, onTag, uaRule} from "./ua-rule.js";

export const LISTBOX_ROWS = 4;

const LISTBOX_ROW_HEIGHT = 18;

const LISTBOX_ROW = {
  flexShrink: 0,
  height: LISTBOX_ROW_HEIGHT,
  paddingLeft: 4,
  paddingRight: 4,
  whiteSpace: "nowrap",
} as const;

export function selectUaRules(): readonly CrUaRule[] {
  return [
    uaRule("select", {
      display: "flex",
      flexDirection: "row",
      alignItems: "center",
      flexShrink: 0,
      gap: 4,
      paddingTop: 1,
      paddingBottom: 1,
      paddingLeft: 4,
      paddingRight: 6,
      borderWidth: 1,
      borderColor: ControlColor.FieldBorder,
      borderRadius: 3,
      backgroundColor: "#ffffff",
      color: "#000000",
      cursor: "default",
    }),
    uaRule("select", FADED_CONTROL, "disabled"),
    uaRule(SelectLabelPart.Label, {...CONTROL_PART, flexGrow: 1, flexShrink: 1, whiteSpace: "nowrap"}),
    uaRule(SelectLabelPart.Arrow, {
      ...CONTROL_PART,
      width: 6,
      height: 6,
      marginBottom: 3,
      borderRightWidth: 1.5,
      borderBottomWidth: 1.5,
      borderColor: "#555555",
      transform: "rotate(45deg)",
    }),
    uaRule(SelectPopupPart.Backdrop, {position: "absolute", left: 0, top: 0, right: 0, bottom: 0}),
    uaRule(SelectPopupPart.Popup, {
      display: "flex",
      flexDirection: "column",
      paddingTop: 4,
      paddingBottom: 4,
      borderWidth: 1,
      borderColor: ControlColor.FieldBorder,
      borderRadius: 4,
      backgroundColor: "#ffffff",
      boxShadow: "0 4px 12px rgba(0, 0, 0, 0.25)",
      overflowY: "auto",
    }),
    uaRule(SelectPopupPart.Option, {
      paddingTop: 4,
      paddingBottom: 4,
      paddingLeft: 8,
      paddingRight: 12,
      color: "#000000",
      whiteSpace: "nowrap",
    }),
    attrRule(SelectPopupPart.Option, "selected", {fontWeight: 600}),
    attrRule(SelectPopupPart.Option, "data-active", {backgroundColor: ControlColor.Accent, color: ControlColor.AccentText}),
    attrRule(SelectPopupPart.Option, "disabled", {color: "#a0a0a0"}),
    ...listboxUaRules(),
  ];
}

function listboxHeight(rows: number): number {
  return rows * LISTBOX_ROW_HEIGHT + 4;
}

export function listboxRowsRule(size: string, rows: number): CrUaRule {
  const attrs = [
    ["role", "=", "listbox"],
    ["size", "=", size],
  ] as const;

  return [`select[role=listbox][size=${size}]`, onTag("select", {attrs}), {height: listboxHeight(rows)}];
}

function listboxUaRules(): readonly CrUaRule[] {
  return [
    attrRule(
      "select",
      "role",
      {
        flexDirection: "column",
        alignItems: "stretch",
        gap: 0,
        paddingLeft: 0,
        paddingRight: 0,
        height: listboxHeight(LISTBOX_ROWS),
        overflowY: "auto",
      },
      "listbox",
    ),
    attrRule("option", "role", LISTBOX_ROW, "option"),
    attrRule("option", "data-active", {backgroundColor: "#e8e8e8"}, "true"),
    attrRule("option", "aria-selected", {backgroundColor: ControlColor.Accent, color: ControlColor.AccentText}, "true"),
    attrRule("option", "disabled", {color: "#a0a0a0"}),
    attrRule("optgroup", "role", {display: "flex", flexDirection: "column"}, "group"),
    uaRule(ListboxPart.OptgroupLabel, {...LISTBOX_ROW, ...CONTROL_PART, fontWeight: 700}),
  ];
}
