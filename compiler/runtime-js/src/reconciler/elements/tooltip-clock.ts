export interface CrTooltipClock {
  setTimeout(run: () => void, ms: number): unknown;
  clearTimeout(id: unknown): void;
  frame(run: () => void): void;
}

export const systemClock: CrTooltipClock = {
  setTimeout: (run, ms) => setTimeout(run, ms),
  clearTimeout: (id) => clearTimeout(id as ReturnType<typeof setTimeout>),
  frame(run) {
    if (typeof requestAnimationFrame === "function") {
      requestAnimationFrame(() => requestAnimationFrame(() => run()));
    } else {
      setTimeout(run, 32);
    }
  },
};
