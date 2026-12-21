import {translateProps, type CrTranslatedProps} from "../css/translate.js";
import type {CrLayoutMode} from "../modules.js";
import type {CrDeclarations, CrDomDocument, CrDomElement} from "../types.js";
import applyStyleDiff from "./style-diff.js";
import type {CrWebNode} from "./types.js";

type CrFocusRequest = (node: CrWebNode, focused: boolean) => void;

function applyAttrs(node: CrWebNode, next: CrDeclarations): void {
  for (const key in node.attrs) {
    if (next[key] === undefined) node.element.removeAttribute(key);
  }

  for (const key in next) {
    if (node.attrs[key] !== next[key]) node.element.setAttribute(key, next[key]);
  }

  node.attrs = next;
}

function applyText(node: CrWebNode, text: string | null): void {
  const ownsContent = node.children.length === 0 && typeof node.props.textRuns !== "string";
  if (text !== null && text !== node.text && ownsContent) node.element.textContent = text;

  if (text === null && node.text !== null && ownsContent) node.element.textContent = "";

  node.text = text;
}

function applyMarkup(node: CrWebNode): void {
  const markup = typeof node.props.markup === "string" ? node.props.markup : "";
  if (markup === node.text) return;

  node.element.innerHTML = markup;
  node.text = markup;
}

function select(element: CrDomElement, start: number, end: number): void {
  try {
    element.setSelectionRange(start, end);
  } catch {
    return;
  }
}

function placeCaret(node: CrWebNode, caretPosition: number, length: number): void {
  const position = Math.max(0, Math.min(length, caretPosition));
  select(node.element, position, position);
}

function replaceValue(element: CrDomElement, value: string, document: CrDomDocument): void {
  const focused = document.activeElement === element;
  const start = Math.min(element.selectionStart ?? value.length, value.length);
  const end = Math.min(element.selectionEnd ?? value.length, value.length);
  element.value = value;
  if (focused) select(element, start, end);
}

function applyFocus(node: CrWebNode, focused: boolean, document: CrDomDocument, requestFocus: CrFocusRequest): void {
  requestFocus(node, focused);

  const isActive = document.activeElement === node.element;
  if (focused && !isActive) node.element.focus();

  if (!focused && isActive) node.element.blur();
}

function applyTextInput(node: CrWebNode, translated: CrTranslatedProps, document: CrDomDocument, requestFocus: CrFocusRequest | null): void {
  const value = translated.value ?? "";
  if (node.element.value !== value) replaceValue(node.element, value, document);

  node.text = value;

  if (translated.caretPos !== null) placeCaret(node, translated.caretPos, value.length);

  if (translated.focused !== null && requestFocus) applyFocus(node, translated.focused, document, requestFocus);
}

export default function applyNodeProps(node: CrWebNode, assetsBase: string, layoutMode: CrLayoutMode, document: CrDomDocument, requestFocus: CrFocusRequest | null): void {
  const translated = translateProps(node.type, node.props, assetsBase, layoutMode);

  applyStyleDiff(node.element, node.css, translated.css);
  node.css = translated.css;
  applyAttrs(node, translated.attrs);

  if (node.type === "text") applyText(node, translated.text);

  if (node.type === "textinput") applyTextInput(node, translated, document, requestFocus);

  if (node.type === "svg") applyMarkup(node);
}
