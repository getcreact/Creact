export function revokedProxy(): unknown {
  const {proxy, revoke} = Proxy.revocable({}, {});
  revoke();

  return proxy;
}

export function throwingKeysProxy(): unknown {
  return new Proxy(
    {},
    {
      ownKeys() {
        throw new Error("trap");
      },
    },
  );
}
