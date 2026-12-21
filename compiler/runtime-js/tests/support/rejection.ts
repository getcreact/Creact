export async function rejection(promise: Promise<unknown>): Promise<unknown> {
  try {
    await promise;
  } catch (error) {
    return error;
  }

  throw new Error("expected a rejection");
}

export async function rejectionName(promise: Promise<unknown>): Promise<string> {
  const error = await rejection(promise);

  return error instanceof Error ? error.name : String(error);
}
