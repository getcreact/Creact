import {describe, expect, test} from "bun:test";

import type {CrEffectValue} from "../src/cascade/declaration-effect";
import {pseudoElementEffect} from "../src/cascade/pseudo-element";
import type {CrPseudoElement} from "../src/cascade/types";

function mapped(element: CrPseudoElement, effect: Record<string, CrEffectValue>) {
  const warnings: string[] = [];
  const out = pseudoElementEffect(element, new Map(Object.entries(effect)), (message) => warnings.push(message));

  return {props: Object.fromEntries(out), warnings};
}

describe("pseudoElementEffect", () => {
  test("::placeholder color becomes placeholderColor", () => {
    expect(mapped("placeholder", {color: "#999999"})).toEqual({
      props: {placeholderColor: "#999999"},
      warnings: [],
    });
  });

  test("::selection background-color becomes selectionColor", () => {
    expect(mapped("selection", {backgroundColor: "#3366ff"})).toEqual({
      props: {selectionColor: "#3366ff"},
      warnings: [],
    });
  });

  test("any other property is dropped with a warning in CSS names", () => {
    expect(mapped("selection", {fontSize: 12, color: "#000000"})).toEqual({
      props: {},
      warnings: ["::selection font-size dropped (only background-color applies to the input)", "::selection color dropped (only background-color applies to the input)"],
    });
  });

  test("a reset of another property is dropped silently", () => {
    expect(mapped("placeholder", {color: "#999999", backgroundImage: null})).toEqual({
      props: {placeholderColor: "#999999"},
      warnings: [],
    });
  });

  test("a reset of the mapped property is kept", () => {
    expect(mapped("placeholder", {color: null}).props).toEqual({placeholderColor: null});
  });
});
