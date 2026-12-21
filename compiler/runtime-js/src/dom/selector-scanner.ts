import {IDENT, selectorError, unescapeCss} from "./selector-syntax.js";

export class CrSelectorScanner {
  protected position = 0;

  constructor(
    protected readonly text: string,
    protected readonly selector: string,
  ) {}

  protected fail(reason: string): never {
    throw selectorError(this.selector, reason);
  }

  isDone(): boolean {
    return this.position >= this.text.length;
  }

  protected peek(): string {
    return this.text.charAt(this.position);
  }

  protected rest(): string {
    return this.text.slice(this.position);
  }

  protected skipSpace(): boolean {
    const start = this.position;
    while (/\s/.test(this.peek())) this.position++;

    return this.position > start;
  }

  protected ident(): string {
    const match = IDENT.exec(this.rest());
    if (!match) this.fail(`expected a name at ${this.position}`);

    this.position += match[0].length;

    return unescapeCss(match[0]);
  }

  protected parenthesized(): string {
    if (this.peek() !== "(") this.fail("expected (");

    let depth = 0;
    const start = this.position + 1;
    for (; this.position < this.text.length; this.position++) {
      const char = this.peek();
      if (char === "(") depth++;
      else if (char === ")" && --depth === 0) {
        const inner = this.text.slice(start, this.position);
        this.position++;

        return inner;
      } else if (char === '"' || char === "'") this.skipString();
    }

    return this.fail("unclosed (");
  }

  protected skipString(): void {
    const quote = this.peek();
    for (this.position++; this.position < this.text.length && this.peek() !== quote; this.position++) {
      if (this.peek() === "\\") this.position++;
    }
  }

  protected string(): string {
    const quote = this.peek();
    const start = this.position + 1;
    this.skipString();
    if (this.peek() !== quote) this.fail("unclosed string");

    const value = this.text.slice(start, this.position);
    this.position++;

    return unescapeCss(value);
  }
}
