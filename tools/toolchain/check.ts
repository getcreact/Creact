export type Status = "PASS" | "WARN" | "FAIL";

export interface Check {
  readonly name: string;
  readonly status: Status;
  readonly detail: string;
  readonly fix: readonly string[];
  readonly required: boolean;
}

export function pass(name: string, detail: string, required = true): Check {
  return {name, status: "PASS", detail, fix: [], required};
}

export function fail(name: string, detail: string, fix: readonly string[]): Check {
  return {name, status: "FAIL", detail, fix, required: true};
}

export function warn(name: string, detail: string, fix: readonly string[]): Check {
  return {name, status: "WARN", detail, fix, required: false};
}
