import {defineMethod} from "../define.js";
import {cachedFormatter} from "../formatter-cache.js";
import {CrNumberFormat} from "./number-format.js";

const numberValueOf = Number.prototype.valueOf;

function thisNumberValue(receiver: unknown): number {
  try {
    return numberValueOf.call(receiver as number);
  } catch {
    throw new TypeError("Number.prototype.toLocaleString requires that 'this' be a Number");
  }
}

function thisBigIntValue(receiver: unknown): bigint {
  try {
    return BigInt.prototype.valueOf.call(receiver as bigint);
  } catch {
    throw new TypeError("BigInt.prototype.toLocaleString requires that 'this' be a BigInt");
  }
}

export function patchNumberLocaleMethods(): void {
  const formatterFor = cachedFormatter(32, (locales, options) => new CrNumberFormat(locales as never, options as never));

  defineMethod(Number.prototype, "toLocaleString", function (this: unknown, ...args: unknown[]) {
    const value = thisNumberValue(this);

    return formatterFor(args[0], args[1]).format(value);
  });

  if (typeof BigInt === "function") {
    defineMethod(BigInt.prototype, "toLocaleString", function (this: unknown, ...args: unknown[]) {
      const value = thisBigIntValue(this);

      return formatterFor(args[0], args[1]).format(value);
    });
  }
}
