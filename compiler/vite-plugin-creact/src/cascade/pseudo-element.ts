import type {CrEffectValue} from "./declaration-effect.js";
import type {CrPseudoElement} from "./types.js";

const ELEMENT_PROPS: Readonly<Record<CrPseudoElement, Readonly<Record<string, string>>>> = {
  placeholder: {color: "placeholderColor"},
  selection: {backgroundColor: "selectionColor"},
};

function cssName(prop: string): string {
  return prop.replace(/[A-Z]/g, (upper) => `-${upper.toLowerCase()}`);
}

export function pseudoElementEffect(element: CrPseudoElement, effect: ReadonlyMap<string, CrEffectValue>, warn: (message: string) => void): ReadonlyMap<string, CrEffectValue> {
  const names = ELEMENT_PROPS[element];
  const supported = Object.keys(names).map(cssName).join(", ");
  const out = new Map<string, CrEffectValue>();
  for (const [prop, value] of effect) {
    const mapped = names[prop];
    if (mapped) out.set(mapped, value);
    else if (value !== null) {
      warn(`::${element} ${cssName(prop)} dropped (only ${supported} applies to the input)`);
    }
  }

  return out;
}
