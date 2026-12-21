import {typePrefix} from "./reflect.js";
import type {CrInspectContext, CrInspectKey} from "./types.js";

const FRAME_LINE = /^\s*at\s/;
const DUPLICATE_KEYS = ["name", "message", "stack"] as const;

function isFrame(line: string): boolean {
  return FRAME_LINE.test(line);
}

export function stackFrames(stack: unknown, skip: number): string[] {
  return typeof stack === "string" ? stack.split("\n").filter(isFrame).slice(skip) : [];
}

function errorHeader(error: Error): string {
  const name = error.name === undefined ? "Error" : String(error.name);
  const message = error.message === undefined ? "" : String(error.message);
  if (name === "") return message;

  return message === "" ? name : `${name}: ${message}`;
}

function readStack(error: Error): unknown {
  try {
    return error.stack;
  } catch {
    return undefined;
  }
}

function errorStack(error: Error): string {
  const stack = readStack(error);
  const header = errorHeader(error);
  if (typeof stack !== "string" || stack.trim() === "") return header;
  const lines = stack.split("\n");
  if (!isFrame(lines[0])) return stack;

  return `${header}\n${lines.filter(isFrame).join("\n")}`;
}

function removeDuplicateKeys(keys: CrInspectKey[], error: Error, stack: string): void {
  for (const name of DUPLICATE_KEYS) {
    const index = keys.indexOf(name);
    if (index !== -1 && stack.indexOf(String(error[name])) !== -1) keys.splice(index, 1);
  }
}

function improveStack(stack: string, ctorName: string | null, name: string, tag: string): string {
  let headerLength = name.length;
  const regular = name.endsWith("Error") && stack.startsWith(name) && (stack.length === headerLength || stack[headerLength] === ":" || stack[headerLength] === "\n");
  if (ctorName !== null && !regular) return stack;
  let fallback = "Error";
  if (ctorName === null) {
    const start = /^([A-Z][a-z_ A-Z0-9[\]()-]+)(?::|\n\s+at)/.exec(stack) ?? /^([a-z_A-Z0-9-]*Error)$/.exec(stack);
    fallback = start?.[1] ?? "";
    headerLength = fallback.length;
    fallback = fallback || "Error";
  }
  const prefix = typePrefix(ctorName, tag, fallback).slice(0, -1);
  if (name === prefix) return stack;
  if (prefix.indexOf(name) !== -1) {
    return headerLength === 0 ? `${prefix}: ${stack}` : prefix + stack.slice(headerLength);
  }

  return `${prefix} [${name}]${stack.slice(headerLength)}`;
}

export function formatError(context: CrInspectContext, error: Error, ctorName: string | null, tag: string, keys: CrInspectKey[]): string {
  const name = error.name != null ? String(error.name) : "Error";
  let stack = errorStack(error);
  if (!context.showHidden) removeDuplicateKeys(keys, error, stack);
  if ("cause" in error && keys.indexOf("cause") === -1) keys.push("cause");
  const errors = (error as {errors?: unknown}).errors;
  if (Array.isArray(errors) && keys.indexOf("errors") === -1) keys.push("errors");
  stack = improveStack(stack, ctorName, name, tag);
  const message = typeof error.message === "string" ? error.message : "";
  let messageEnd = (message && stack.indexOf(message)) || -1;
  if (messageEnd !== -1) messageEnd += message.length;
  if (stack.indexOf("\n    at", messageEnd) === -1) stack = `[${stack}]`;
  if (context.indentation !== 0) {
    stack = stack.split("\n").join(`\n${" ".repeat(context.indentation)}`);
  }

  return stack;
}
