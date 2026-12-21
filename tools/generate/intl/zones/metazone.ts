import {METAZONES} from "../metazones.ts";

interface MetazoneNames {
  readonly std: string;
  readonly dst: string;
}

export type GoldenNames = readonly (readonly [string, MetazoneNames])[];

const JANUARY = Date.UTC(2026, 0, 15);
const JULY = Date.UTC(2026, 6, 15);

function longZoneName(zone: string, at: number): string {
  const part = new Intl.DateTimeFormat("en-US", {timeZone: zone, timeZoneName: "long"}).formatToParts(at).find((p) => p.type === "timeZoneName");
  if (!part) throw new Error(`gen-zones: no long name for ${zone}`);

  return part.value;
}

export function goldenNames(): GoldenNames {
  return METAZONES.map(([id, zone]) => [id, {std: longZoneName(zone, JANUARY), dst: longZoneName(zone, JULY)}]);
}

export function metazoneOf(zone: string, golden: GoldenNames): string {
  const winter = longZoneName(zone, JANUARY);
  const summer = longZoneName(zone, JULY);
  const match = golden.find(([, names]) => names.std === winter && (summer === winter || names.dst === summer));

  return match ? match[0] : "";
}
