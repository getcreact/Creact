let flusher: (() => void) | null = null;

export function setSyncWorkFlusher(flush: (() => void) | null): (() => void) | null {
  const previous = flusher;
  flusher = flush;

  return previous;
}

export function flushSyncWork(): void {
  flusher?.();
}
