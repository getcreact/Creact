import {subjectOf} from "./selector-compound.js";
import type {CrAncestorStep, CrCompoundTest, CrSelectorContext} from "./selector-match.js";
import type {CrCombinator, CrComplex, CrCompound} from "./types.js";

export function hasConditions(compound: CrCompound): boolean {
  const {tag, attrs, pseudo, not, any, has, element} = compound;

  return tag !== null || attrs.length > 0 || pseudo.length > 0 || not.length > 0 || any.length > 0 || has.length > 0 || element !== null;
}

export function isBareRoot(compound: CrCompound): boolean {
  return compound.root && compound.classes.length === 0 && compound.states.length === 0 && !hasConditions(compound);
}

function addStates(test: CrCompoundTest, states: readonly string[]): void {
  const [first, ...rest] = states;
  if (first === undefined) return;

  if (rest.length === 0) test.state = first;
  else test.states = [...states];
}

function compoundTest(compound: CrCompound, states: readonly string[]): CrCompoundTest {
  const test: CrCompoundTest = {};
  if (compound.tag !== null) test.tag = compound.tag;

  addStates(test, states);

  if (compound.attrs.length > 0) test.attrs = compound.attrs;

  if (compound.pseudo.length > 0) test.pseudo = compound.pseudo;

  if (compound.not.length > 0) test.not = compound.not;

  if (compound.any.length > 0) test.any = compound.any;

  if (compound.has.length > 0) test.has = compound.has;

  if (compound.root) test.root = true;

  return test;
}

function stepOf(compound: CrCompound, combinator: CrCombinator | undefined): CrAncestorStep {
  const step: CrAncestorStep = {classes: compound.classes, ...compoundTest(compound, compound.states)};
  if (combinator === "child") step.child = true;
  else if (combinator === "next" || combinator === "sibling") step.rel = combinator;

  return step;
}

function upSteps(complex: CrComplex): CrAncestorStep[] {
  const steps: CrAncestorStep[] = [];
  let nearerBareRoot = false;
  const ancestors = [...complex.compounds.slice(0, -1).entries()].reverse();
  for (const [index, compound] of ancestors) {
    const bareRoot = isBareRoot(compound);
    if (bareRoot && nearerBareRoot) continue;

    steps.push(stepOf(compound, complex.combinators[index]));
    nearerBareRoot = bareRoot;
  }

  return steps;
}

export function selectorContext(complex: CrComplex, self: readonly string[], states: readonly string[]): CrSelectorContext {
  const out: CrSelectorContext = {};
  if (self.length > 0) out.self = self;

  const test = compoundTest(subjectOf(complex), states);
  if (Object.keys(test).length > 0) out.is = test;

  const up = upSteps(complex);
  if (up.length > 0) out.up = up;

  return out;
}

export function nestedContext(complex: CrComplex): CrSelectorContext {
  const subject = subjectOf(complex);

  return selectorContext(complex, subject.classes, subject.states);
}
