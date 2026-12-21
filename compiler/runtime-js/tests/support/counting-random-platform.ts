const globals = globalThis as {__cr_platform?: unknown};

export function installCountingRandomPlatform(): void {
  let next = 1;
  globals.__cr_platform = {
    getRandomValues: (view: Uint8Array) => {
      for (let index = 0; index < view.length; index++) {
        view[index] = next++ & 0xff;
      }
    },
  };
}

export function removeRandomPlatform(): void {
  delete globals.__cr_platform;
}
