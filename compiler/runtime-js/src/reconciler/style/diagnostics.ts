import * as React from "react";

import {isEventProp} from "../event-handlers.js";
import {isHandledEventProp} from "../handler-table.js";
import {clearDevWarnings, DevWarningKind, devWarnOnce, isDevBuild} from "./dev-warnings.js";
import {tagOfProps} from "./element-tag.js";
import expandInlineShorthand from "./inline-shorthand.js";
import {NATIVE_KEYS} from "./native-capabilities.js";
import type {CrStyleObject} from "./types.js";
import coerceCssValue, {resetCalcWarnings} from "./value-coercion.js";

type CrElementLabel = () => string;

const UNSUPPORTED_PROPS: Readonly<Record<string, string>> = {
  dangerouslySetInnerHTML: "HTML strings are not parsed, nothing is rendered",
  draggable: "drag and drop is not implemented, the element can't be dragged",
  contentEditable: "rich text editing is not implemented, use a text input",
};

const PROPS_READ_BY_TYPE: Readonly<Record<string, ReadonlySet<string>>> = {
  svg: new Set(["title"]),
};

let checkedProps = new WeakSet<object>();

export function resetDevWarnings(): void {
  checkedProps = new WeakSet();
  resetCalcWarnings();
  clearDevWarnings();
}

function ownerName(): string {
  try {
    const capture = (React as {captureOwnerStack?: () => string | null}).captureOwnerStack;
    const name = /at ([A-Z][\w$]*)/.exec(capture?.() ?? "")?.[1];

    return name ? ` in <${name}>` : "";
  } catch {
    return "";
  }
}

function describeElement(type: string, props: Record<string, unknown>): string {
  const className = props.className;
  const classes = Array.isArray(className) ? className.filter(Boolean).join(" ") : className;
  const tag = tagOfProps(props) ?? type;

  return typeof classes === "string" && classes.length > 0 ? `<${tag} className="${classes}">` : `<${tag}>`;
}

function valueText(value: unknown): string {
  return typeof value === "string" ? JSON.stringify(value) : String(value);
}

function inlineEntries(style: CrStyleObject): [string, unknown][] {
  const out: [string, unknown][] = [];
  for (const key in style) {
    const value = style[key];
    const longhands = expandInlineShorthand(style, key, value);
    if (longhands) out.push(...Object.entries(longhands));
    else out.push([key, value]);
  }

  return out;
}

function labelOnce(describe: CrElementLabel): CrElementLabel {
  let label: string | undefined;

  return () => {
    label ??= describe();

    return label;
  };
}

function checkInlineValue(label: CrElementLabel, key: string, value: unknown): void {
  if (value == null || typeof value === "boolean" || typeof value === "number") return;

  if (typeof value !== "string") {
    const where = label();
    devWarnOnce(`inline-type:${where}:${key}`, DevWarningKind.InlineStyle, `style.${key} on ${where} has a ${typeof value} value, which is ignored (use a string or number)`);

    return;
  }

  if (!value.includes("var(") && coerceCssValue(key, value) === undefined) {
    const where = label();
    devWarnOnce(`inline-value:${where}:${key}:${value}`, DevWarningKind.InlineStyle, `style.${key}: ${valueText(value)} on ${where} is not supported and is ignored`);
  }
}

function checkInlineEntries(label: CrElementLabel, style: CrStyleObject): void {
  for (const [key, value] of inlineEntries(style)) {
    if (key.startsWith("--")) continue;

    if (!NATIVE_KEYS.has(key)) {
      const where = label();
      devWarnOnce(`inline-key:${where}:${key}`, DevWarningKind.InlineStyle, `style.${key} on ${where} is not supported by creact and is ignored`);
    } else {
      checkInlineValue(label, key, value);
    }
  }
}

function checkEventProp(label: CrElementLabel, key: string, value: unknown): void {
  if (typeof value !== "function" || isHandledEventProp(key)) return;

  const where = label();
  devWarnOnce(`event:${where}:${key}`, DevWarningKind.EventHandler, `${key} on ${where} is never called: creact does not dispatch this event`);
}

function checkUnsupportedProp(label: CrElementLabel, type: string, key: string): void {
  const reason = UNSUPPORTED_PROPS[key];
  if (!reason || PROPS_READ_BY_TYPE[type]?.has(key)) return;

  const where = label();
  devWarnOnce(`prop:${where}:${key}`, DevWarningKind.ElementProp, `${key} on ${where}: ${reason}`);
}

export function checkElementProps(type: string, props: Record<string, unknown>): void {
  if (!isDevBuild() || checkedProps.has(props)) return;

  checkedProps.add(props);
  const label = labelOnce(() => `${describeElement(type, props)}${ownerName()}`);
  for (const key in props) {
    const value = props[key];
    if (value == null || value === false) continue;

    if (isEventProp(key)) checkEventProp(label, key, value);
    else checkUnsupportedProp(label, type, key);
  }

  const style = props.style;
  if (style && typeof style === "object") checkInlineEntries(label, style as CrStyleObject);
}
