type CrEventTargetResolver = (handle: number) => unknown;

let resolver: CrEventTargetResolver = (handle) => handle;

export function setEventTargetResolver(next: CrEventTargetResolver): void {
  resolver = next;
}

export function eventTargetFor(handle: number): unknown {
  return resolver(handle);
}
