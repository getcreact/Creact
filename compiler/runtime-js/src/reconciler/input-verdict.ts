import {InputVerdict} from "./event-types.js";

export function inputVerdict(stopped: boolean, defaultPrevented: boolean): number {
  return (stopped ? InputVerdict.Stopped : 0) | (defaultPrevented ? InputVerdict.DefaultPrevented : 0);
}

export function isStopped(verdict: unknown): boolean {
  return typeof verdict === "number" ? (verdict & InputVerdict.Stopped) !== 0 : verdict === true;
}

export function isDefaultPrevented(verdict: unknown): boolean {
  return typeof verdict === "number" && (verdict & InputVerdict.DefaultPrevented) !== 0;
}
