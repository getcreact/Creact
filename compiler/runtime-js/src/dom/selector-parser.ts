import type {CrAttrTest, CrContextCondition, CrNthTest, CrRelativeTest} from "../reconciler/style/types.js";
import {conditionOf} from "./selector-condition.js";
import {ANY_FUNCTIONS, ATTR_OPS, NEVER, NEVER_FUNCTIONS, NTH, ROOT_TAGS, STATES, STRUCTURAL} from "./selector-names.js";
import {CrSelectorScanner} from "./selector-scanner.js";
import {IDENT, nthFormula, selectorError, splitTopLevel} from "./selector-syntax.js";
import type {CrCombinator, CrSelectorComplex, CrSelectorCompound} from "./types.js";

const COMBINATORS: Readonly<Record<string, CrCombinator>> = {">": "child", "+": "next", "~": "sibling"};

const RELATIVE_COMBINATORS: Readonly<Record<string, CrRelativeTest["rel"]>> = {">": "child", "+": "next", "~": "sibling"};

function emptyCompound(): CrSelectorCompound {
  return {
    classes: [],
    states: [],
    attrs: [],
    pseudo: [],
    not: [],
    any: [],
    has: [],
    root: false,
    scope: false,
    never: false,
  };
}

class CrSelectorParser extends CrSelectorScanner {
  private attributeOperator(): CrAttrTest[1] {
    const operator = this.peek() === "=" ? "=" : this.text.slice(this.position, this.position + 2);
    if (!ATTR_OPS.has(operator)) this.fail(`unknown attribute operator at ${this.position}`);

    this.position += operator.length;

    return operator as CrAttrTest[1];
  }

  private attributeValue(): string {
    const quoted = this.peek() === '"' || this.peek() === "'";

    return quoted ? this.string() : this.ident();
  }

  private attributeFlag(): "i" | undefined {
    const flag = this.peek().toLowerCase();
    if (flag !== "i" && flag !== "s") return undefined;

    this.position++;
    this.skipSpace();

    return flag === "i" ? "i" : undefined;
  }

  private attribute(): CrAttrTest {
    this.position++;
    this.skipSpace();
    const name = this.ident().toLowerCase();
    this.skipSpace();
    if (this.peek() === "]") {
      this.position++;

      return [name];
    }

    const operator = this.attributeOperator();
    this.skipSpace();
    const value = this.attributeValue();
    this.skipSpace();
    const flag = this.attributeFlag();
    if (this.peek() !== "]") this.fail("expected ]");

    this.position++;

    return flag ? [name, operator, value, flag] : [name, operator, value];
  }

  private pseudoElement(compound: CrSelectorCompound): void {
    this.position++;
    this.ident();
    if (this.peek() === "(") this.parenthesized();

    compound.never = true;
  }

  private pseudoClass(compound: CrSelectorCompound): void {
    this.position++;
    if (this.peek() === ":") {
      this.pseudoElement(compound);

      return;
    }

    const name = this.ident().toLowerCase();
    if (this.peek() === "(") this.functionalPseudo(compound, name, this.parenthesized());
    else this.simplePseudo(compound, name);
  }

  private simplePseudo(compound: CrSelectorCompound, name: string): void {
    if (STATES.has(name)) compound.states.push(name);
    else if (STRUCTURAL.has(name)) compound.pseudo.push(name);
    else if (name === "root") compound.root = true;
    else if (name === "scope") compound.scope = true;
    else if (NEVER.has(name)) compound.never = true;
    else this.fail(`unknown pseudo-class :${name}`);
  }

  private nthPseudo(nth: CrNthTest["nth"], args: string): CrNthTest {
    const [formula = "", ofPart] = args.split(/\s+of\s+/i);
    const {a, b} = nthFormula(formula, this.selector);

    return ofPart ? {nth, a, b, of: parseList(ofPart, this.selector)} : {nth, a, b};
  }

  private functionalPseudo(compound: CrSelectorCompound, name: string, args: string): void {
    const nth = NTH[name];
    if (nth) compound.pseudo.push(this.nthPseudo(nth, args));
    else if (name === "not") compound.not.push(...parseList(args, this.selector));
    else if (ANY_FUNCTIONS.has(name)) compound.any.push(parseList(args, this.selector));
    else if (name === "has") compound.has.push(...parseRelativeList(args, this.selector));
    else if (NEVER_FUNCTIONS.has(name)) compound.never = true;
    else this.fail(`unknown pseudo-class :${name}()`);
  }

  private typeSelector(compound: CrSelectorCompound): boolean {
    if (this.peek() === "*") {
      this.position++;

      return true;
    }

    if (!IDENT.test(this.rest())) return false;

    const tag = this.ident().toLowerCase();
    if (ROOT_TAGS.has(tag)) compound.root = true;
    else compound.tag = tag;

    return true;
  }

  private simpleSelector(compound: CrSelectorCompound): boolean {
    const char = this.peek();
    if (char === "#") {
      this.position++;
      compound.attrs.push(["id", "=", this.ident()]);
    } else if (char === ".") {
      this.position++;
      compound.classes.push(this.ident());
    } else if (char === "[") compound.attrs.push(this.attribute());
    else if (char === ":") this.pseudoClass(compound);
    else return false;

    return true;
  }

  private compound(): CrSelectorCompound | null {
    const compound = emptyCompound();
    let found = this.typeSelector(compound);
    while (this.simpleSelector(compound)) found = true;

    return found ? compound : null;
  }

  complex(): CrSelectorComplex {
    const complex: CrSelectorComplex = {compounds: [], combinators: []};
    this.skipSpace();
    for (;;) {
      const compound = this.compound();
      if (!compound) this.fail(`expected a selector at ${this.position}`);

      complex.compounds.push(compound);
      const spaced = this.skipSpace();
      if (this.isDone()) return complex;

      const char = this.peek();
      const combinator = COMBINATORS[char];
      if (combinator) {
        this.position++;
        this.skipSpace();
        complex.combinators.push(combinator);
      } else if (spaced) complex.combinators.push("descendant");
      else this.fail(`unexpected '${char}' at ${this.position}`);
    }
  }
}

export function parseList(text: string, selector: string): CrContextCondition[] {
  return splitTopLevel(text).map((part) => {
    const parser = new CrSelectorParser(part.trim(), selector);
    if (parser.isDone()) throw selectorError(selector, "empty selector");

    return conditionOf(parser.complex());
  });
}

function relativeTest(part: string, selector: string): CrRelativeTest {
  const text = part.trim();
  const rel = RELATIVE_COMBINATORS[text.charAt(0)] ?? "desc";
  const relative = rel === "desc" ? text : text.slice(1);
  const complex = new CrSelectorParser(relative.trim(), selector).complex();
  if (complex.compounds.length > 1) throw selectorError(selector, ":has() supports one compound after its combinator");

  return {rel, sel: conditionOf(complex)};
}

function parseRelativeList(text: string, selector: string): CrRelativeTest[] {
  return splitTopLevel(text).map((part) => relativeTest(part, selector));
}
