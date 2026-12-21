import type {CrDomDocument, CrDomElement} from "../types.js";
import {createElement} from "./elements.js";

const MAX_LOG_LINES = 400;

export class LogPanel {
  readonly element: CrDomElement;

  constructor(private readonly document: CrDomDocument) {
    this.element = createElement(document, "div", "cr-log cr-debug-panel");
  }

  append(line: string): void {
    const row = createElement(this.document, "div", "cr-log-line");
    row.textContent = line;
    this.element.appendChild(row);

    while (this.element.children.length > MAX_LOG_LINES) {
      const oldest = this.element.children[0];
      if (!oldest) break;

      this.element.removeChild(oldest);
    }

    this.element.scrollTop = this.element.scrollHeight;
  }

  clear(): void {
    this.element.innerHTML = "";
  }
}
