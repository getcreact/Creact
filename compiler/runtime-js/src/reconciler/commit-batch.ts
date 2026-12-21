type CrCommitTask<T extends object> = (target: T) => void;

const pending = new Map<CrCommitTask<never>, Set<object>>();

let open = false;

export function openCommitBatch(): void {
  open = true;
}

export function deferToCommitEnd<T extends object>(task: CrCommitTask<T>, target: T): void {
  if (!open) {
    task(target);

    return;
  }

  let targets = pending.get(task);
  if (!targets) {
    targets = new Set();
    pending.set(task, targets);
  }

  targets.add(target);
}

function runPending(): void {
  const batches = [...pending];
  pending.clear();
  for (const [task, targets] of batches) {
    for (const target of targets) (task as CrCommitTask<object>)(target);
  }
}

export function closeCommitBatch(): void {
  open = false;
  runPending();
}

export function discardCommitBatch(): void {
  open = false;
  pending.clear();
}
