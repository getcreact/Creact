type CrHostTransitionStarter = (formFiber: unknown, pendingState: unknown, action: unknown, formData: unknown) => void;

let starter: CrHostTransitionStarter | null = null;

export function setHostTransitionStarter(next: CrHostTransitionStarter | null): void {
  starter = next;
}

export function startFormTransition(formFiber: unknown, pendingState: unknown, action: unknown, formData: unknown): void {
  starter?.(formFiber, pendingState, action, formData);
}
