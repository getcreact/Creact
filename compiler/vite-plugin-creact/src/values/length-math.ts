import {asArray, asObject} from "./lcss.js";
import {addParts, fromLengthParts, lengthParts, quantityText, SCALED_TERMS} from "./length-parts.js";
import {effectNum} from "./number-format.js";
import type {CrLeafResolver, CrQuantity, CrQuantityKind, CrQuantityResult, CrUnresolvedQuantity} from "./types.js";

type CrComparison = "min" | "max" | "clamp";

export function isQuantity(result: CrQuantityResult): result is CrQuantity {
  return "kind" in result;
}

function unresolved(reason: string): CrUnresolvedQuantity {
  return {reason};
}

function exprQuantity(text: string): CrQuantity {
  return {kind: "expr", value: 0, text};
}

function isLengthLike(quantity: CrQuantity): boolean {
  return quantity.kind !== "number";
}

function mixingSum(left: CrQuantity, right: CrQuantity): CrUnresolvedQuantity {
  return unresolved(`calc() mixing ${left.kind} and ${right.kind} values`);
}

function sumWithExpression(left: CrQuantity, right: CrQuantity): CrQuantityResult {
  if (!isLengthLike(left) || !isLengthLike(right)) return mixingSum(left, right);

  return exprQuantity(`calc(${quantityText(left)} + ${quantityText(right)})`);
}

function sumQuantities(left: CrQuantity, right: CrQuantity): CrQuantityResult {
  if (left.kind === "number" && right.kind === "number") {
    return {kind: "number", value: left.value + right.value};
  }

  if (left.kind === "expr" || right.kind === "expr") return sumWithExpression(left, right);

  const leftParts = lengthParts(left);
  const rightParts = lengthParts(right);

  return leftParts == null || rightParts == null ? mixingSum(left, right) : fromLengthParts(addParts(leftParts, rightParts));
}

function scaleQuantity(quantity: CrQuantity, scale: number): CrQuantity {
  if (quantity.kind === "expr") return exprQuantity(`calc(${effectNum(scale)} * ${quantityText(quantity)})`);

  const scaled: CrQuantity = {kind: quantity.kind, value: quantity.value * scale};
  for (const term of SCALED_TERMS) {
    const value = quantity[term];
    if (value != null) scaled[term] = value * scale;
  }

  return scaled;
}

function evaluateSum(terms: readonly unknown[], resolveLeaf: CrLeafResolver): CrQuantityResult {
  let total: CrQuantity | null = null;
  for (const term of terms) {
    const quantity = evaluateCalc(term, resolveLeaf);
    if (!isQuantity(quantity)) return quantity;

    const next: CrQuantityResult = total == null ? quantity : sumQuantities(total, quantity);
    if (!isQuantity(next)) return next;

    total = next;
  }

  return total ?? unresolved("empty calc() sum");
}

function evaluateProduct(factors: readonly unknown[], resolveLeaf: CrLeafResolver): CrQuantityResult {
  const [scale, operand] = factors;
  if (typeof scale !== "number") return unresolved("calc() product without a numeric factor");

  const quantity = evaluateCalc(operand, resolveLeaf);
  if (!isQuantity(quantity)) return quantity;

  return scaleQuantity(quantity, scale);
}

function evaluateArguments(args: readonly unknown[], resolveLeaf: CrLeafResolver): CrQuantity[] | CrUnresolvedQuantity {
  const quantities: CrQuantity[] = [];
  for (const arg of args) {
    const quantity = evaluateCalc(arg, resolveLeaf);
    if (!isQuantity(quantity)) return quantity;

    quantities.push(quantity);
  }

  return quantities;
}

function sharedKind(values: readonly CrQuantity[]): CrQuantityKind | null {
  const kind = values[0]?.kind;
  if (kind == null) return null;

  return values.every((quantity) => quantity.kind === kind) ? kind : null;
}

function compareNumbers(name: CrComparison, numbers: readonly number[]): number {
  if (name === "min") return Math.min(...numbers);

  if (name === "max") return Math.max(...numbers);

  const [min = 0, preferred = 0, max = 0] = numbers;

  return Math.max(min, Math.min(preferred, max));
}

function kindsOf(values: readonly CrQuantity[]): string {
  return [...new Set(values.map((quantity) => quantity.kind))].join(" and ");
}

function evaluateComparison(name: CrComparison, values: readonly CrQuantity[]): CrQuantityResult {
  const [first] = values;
  if (first == null) return unresolved(`${name}() with no arguments`);

  if (name === "clamp" && values.length !== 3) return unresolved("clamp() needs three arguments");

  const kind = sharedKind(values);
  if (kind === "px" || kind === "percent" || kind === "number") {
    const numbers = values.map((quantity) => quantity.value);

    return {kind, value: compareNumbers(name, numbers)};
  }

  if (!values.every(isLengthLike)) return unresolved(`${name}() mixing ${kindsOf(values)} values`);

  return values.length === 1 ? first : exprQuantity(`${name}(${values.map(quantityText).join(", ")})`);
}

function isComparison(type: unknown): type is CrComparison {
  return type === "min" || type === "max" || type === "clamp";
}

function evaluateMathFunction(mathFunction: unknown, resolveLeaf: CrLeafResolver): CrQuantityResult {
  const node = asObject(mathFunction);
  if (node == null) return unresolved("unrecognized math function");

  if (node.type === "calc") return evaluateCalc(node.value, resolveLeaf);

  if (!isComparison(node.type)) return unresolved(`${String(node.type)}() is not supported`);

  const values = evaluateArguments(asArray(node.value) ?? [], resolveLeaf);

  return Array.isArray(values) ? evaluateComparison(node.type, values) : values;
}

export function evaluateCalc(calc: unknown, resolveLeaf: CrLeafResolver): CrQuantityResult {
  const node = asObject(calc);
  if (node == null) return resolveLeaf(calc);

  switch (node.type) {
    case "number":
      return typeof node.value === "number" ? {kind: "number", value: node.value} : unresolved("calc() number without a value");
    case "value":
      return resolveLeaf(node.value);
    case "sum":
      return evaluateSum(asArray(node.value) ?? [], resolveLeaf);
    case "product":
      return evaluateProduct(asArray(node.value) ?? [], resolveLeaf);
    case "function":
      return evaluateMathFunction(node.value, resolveLeaf);
    default:
      return resolveLeaf(calc);
  }
}
