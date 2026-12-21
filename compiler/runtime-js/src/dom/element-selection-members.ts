import {selectText, textSelection} from "./controls.js";
import type {CrElement} from "./element.js";
import {defineMembers} from "./member-definition.js";

const selectionMembers: ThisType<CrElement> = {
  get selectionStart(): number | null {
    return textSelection(this.__crNode)?.start ?? null;
  },

  set selectionStart(start: number | null) {
    const end = Math.max(this.selectionEnd ?? 0, start ?? 0);
    this.setSelectionRange(start ?? 0, end);
  },

  get selectionEnd(): number | null {
    return textSelection(this.__crNode)?.end ?? null;
  },

  set selectionEnd(end: number | null) {
    this.setSelectionRange(Math.min(this.selectionStart ?? 0, end ?? 0), end ?? 0);
  },

  get selectionDirection(): "forward" | "backward" | "none" | null {
    const selection = textSelection(this.__crNode);
    if (!selection) return null;

    return selection.backward ? "backward" : "forward";
  },

  setSelectionRange(start: number, end: number, direction?: "forward" | "backward" | "none"): void {
    selectText(this.__crNode, start, end, direction === "backward");
  },

  select(): void {
    this.setSelectionRange(0, this.value.length);
  },
};

export default function installSelectionMembers(prototype: object): void {
  defineMembers(prototype, selectionMembers);
}
