import type {CrAncestorStep, CrCompoundTest, CrContextCondition} from "../reconciler/style/types.js";
import type {CrCombinator, CrSelectorComplex, CrSelectorCompound} from "./types.js";

const NEVER_TEST: CrCompoundTest = {not: [{}]};

function statesOf(states: readonly string[]): Pick<CrCompoundTest, "state" | "states"> {
  if (states.length > 1) return {states};

  return states[0] === undefined ? {} : {state: states[0]};
}

function testOf(compound: CrSelectorCompound): CrCompoundTest {
  return {
    ...(compound.tag === undefined ? {} : {tag: compound.tag}),
    ...statesOf(compound.states),
    ...(compound.attrs.length > 0 ? {attrs: compound.attrs} : {}),
    ...(compound.pseudo.length > 0 ? {pseudo: compound.pseudo} : {}),
    ...(compound.not.length > 0 ? {not: compound.not} : {}),
    ...(compound.any.length > 0 ? {any: compound.any} : {}),
    ...(compound.has.length > 0 ? {has: compound.has} : {}),
    ...(compound.root ? {root: true as const} : {}),
    ...(compound.scope ? {scope: true as const} : {}),
  };
}

function compoundTest(compound: CrSelectorCompound): CrCompoundTest {
  return compound.never ? NEVER_TEST : testOf(compound);
}

function ancestorStep(compound: CrSelectorCompound, combinator: CrCombinator | undefined): CrAncestorStep {
  return {
    classes: compound.classes,
    ...compoundTest(compound),
    ...(combinator === "child" ? {child: true as const} : {}),
    ...(combinator === "next" || combinator === "sibling" ? {rel: combinator} : {}),
  };
}

export function conditionOf(complex: CrSelectorComplex): CrContextCondition {
  const ancestors = complex.compounds.slice(0, -1);
  const subject = complex.compounds[ancestors.length];
  if (subject === undefined) return {is: NEVER_TEST};

  const up = ancestors.map((compound, index) => ancestorStep(compound, complex.combinators[index])).reverse();

  return {
    ...(subject.classes.length > 0 ? {self: subject.classes} : {}),
    is: compoundTest(subject),
    ...(up.length > 0 ? {up} : {}),
  };
}
