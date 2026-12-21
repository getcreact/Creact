export function defineMembers(prototype: object, members: object): void {
  for (const [name, descriptor] of Object.entries(Object.getOwnPropertyDescriptors(members))) {
    Object.defineProperty(prototype, name, {...descriptor, enumerable: false, configurable: true});
  }
}
