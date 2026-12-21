let routedInput: unknown = null;

export function setElementRouting(input: unknown): void {
  routedInput = input ?? null;
}

export function routesElements(input: unknown): boolean {
  return routedInput !== null && routedInput === input;
}
