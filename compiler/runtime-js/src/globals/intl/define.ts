export function receiverSlots<T>(map: WeakMap<object, T>, self: unknown, method: string): T {
  const slots = typeof self === "object" && self !== null ? map.get(self) : undefined;
  if (!slots) throw new TypeError(`Method ${method} called on incompatible receiver`);

  return slots;
}

export function callableWithoutNew<T extends abstract new (...args: never[]) => unknown>(intlClass: T): T {
  const callable = new Proxy(intlClass, {
    apply(target, _this, args: unknown[]) {
      return Reflect.construct(target as unknown as new (...args: unknown[]) => unknown, args);
    },
  });
  Object.defineProperty(intlClass.prototype, "constructor", {
    value: callable,
    writable: true,
    configurable: true,
  });

  return callable;
}

export function defineIntlTag(target: object, tag: string): void {
  Object.defineProperty(target, Symbol.toStringTag, {value: tag, configurable: true});
}

export function defineMethod(target: object, name: string, method: object): void {
  Object.defineProperty(method, "name", {value: name, configurable: true});
  Object.defineProperty(target, name, {
    value: method,
    writable: true,
    configurable: true,
    enumerable: false,
  });
}
