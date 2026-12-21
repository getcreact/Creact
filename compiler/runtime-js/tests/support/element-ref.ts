import type {CrElement} from "../../src/dom/element.js";

export class ElementRef {
  current: CrElement | null = null;

  get element(): CrElement {
    if (!this.current) throw new Error("the ref is not attached to an element");

    return this.current;
  }
}
