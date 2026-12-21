import type {CrCalcOperator, CrCalcVal} from "./types.js";

type CrCalcNumber = Extract<CrCalcVal, {kind: "px" | "pct" | "num"}>;

type CrCalcLength = Extract<CrCalcVal, {kind: "px" | "pct" | "mix"}>;

export function mixedCalcText(pct: number, px: number): string {
  return `calc(${pct}% ${px < 0 ? "-" : "+"} ${Math.abs(px)}px)`;
}

function calcToCSS(v: CrCalcVal): string {
  if (v.kind === "px") return `${v.v}px`;

  if (v.kind === "pct") return `${v.v}%`;

  if (v.kind === "num") return `${v.v}`;

  if (v.kind === "mix") return mixedCalcText(v.pct, v.px);

  return v.s;
}

function isLength(v: CrCalcVal): v is CrCalcLength {
  return v.kind === "px" || v.kind === "pct" || v.kind === "mix";
}

function pctOf(v: CrCalcLength): number {
  if (v.kind === "mix") return v.pct;

  return v.kind === "pct" ? v.v : 0;
}

function pxOf(v: CrCalcLength): number {
  if (v.kind === "mix") return v.px;

  return v.kind === "px" ? v.v : 0;
}

function mixed(pct: number, px: number): CrCalcVal {
  if (pct === 0) return {kind: "px", v: px};

  if (px === 0) return {kind: "pct", v: pct};

  return {kind: "mix", pct, px};
}

function scaleMixed(v: Extract<CrCalcVal, {kind: "mix"}>, factor: number): CrCalcVal {
  return mixed(v.pct * factor, v.px * factor);
}

function deferred(op: CrCalcOperator, l: CrCalcVal, r: CrCalcVal): CrCalcVal {
  return {kind: "expr", s: `calc(${calcToCSS(l)} ${op} ${calcToCSS(r)})`};
}

function multiply(l: CrCalcNumber, r: CrCalcNumber): CrCalcVal {
  if (l.kind === "num") return {kind: r.kind, v: l.v * r.v};

  if (r.kind === "num") return {kind: l.kind, v: l.v * r.v};

  return deferred("*", l, r);
}

function divide(l: CrCalcNumber, r: CrCalcNumber): CrCalcVal {
  if (r.kind !== "num" || r.v === 0) return deferred("/", l, r);

  return {kind: l.kind, v: l.v / r.v};
}

function addOrSubtract(op: "+" | "-", l: CrCalcNumber, r: CrCalcNumber): CrCalcVal {
  const v = op === "+" ? l.v + r.v : l.v - r.v;
  if (l.kind === r.kind || r.kind === "num") return {kind: l.kind, v};

  if (l.kind === "num") return {kind: r.kind, v};

  return deferred(op, l, r);
}

function combineMixed(op: CrCalcOperator, l: CrCalcVal, r: CrCalcVal): CrCalcVal {
  if (op === "*" && l.kind === "num" && r.kind === "mix") return scaleMixed(r, l.v);

  if (op === "*" && l.kind === "mix" && r.kind === "num") return scaleMixed(l, r.v);

  if (op === "/" && l.kind === "mix" && r.kind === "num" && r.v !== 0) return scaleMixed(l, 1 / r.v);

  if ((op === "+" || op === "-") && isLength(l) && isLength(r)) {
    const sign = op === "+" ? 1 : -1;

    return mixed(pctOf(l) + sign * pctOf(r), pxOf(l) + sign * pxOf(r));
  }

  return deferred(op, l, r);
}

export function combine(op: CrCalcOperator, l: CrCalcVal, r: CrCalcVal): CrCalcVal {
  if (l.kind === "expr" || r.kind === "expr") return deferred(op, l, r);

  if (l.kind === "mix" || r.kind === "mix") return combineMixed(op, l, r);

  if (op === "*") return multiply(l, r);

  if (op === "/") return divide(l, r);

  if (l.kind !== r.kind && l.kind !== "num" && r.kind !== "num") return combineMixed(op, l, r);

  return addOrSubtract(op, l, r);
}
