export function withStack(error: Error, stack: string | undefined): Error {
  error.stack = stack;

  return error;
}
