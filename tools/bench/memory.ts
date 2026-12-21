import {formatGrid, megabytes} from "./format.js";
import type {BenchMemory, BenchReport} from "./types.js";

interface MemoryMeasures {
  readonly privateBytes: number | null;
  readonly workingSetBytes: number | null;
  readonly gpuLocalBytes: number | null;
  readonly gpuNonLocalBytes: number | null;
  readonly creactGpuTextureBytes: number;
}

export interface MemoryRow {
  readonly scene: string;
  readonly baseline: MemoryMeasures;
  readonly alive: MemoryMeasures;
  readonly added: MemoryMeasures;
  readonly afterHostDestroyed: MemoryMeasures | null;
  readonly leftAfterHostDestroyed: MemoryMeasures | null;
  readonly grownBySecondHost: MemoryMeasures | null;
}

interface MemoryReport {
  readonly driver: string;
  readonly baseline: MemoryMeasures;
  readonly scenes: readonly MemoryRow[];
}

type MeasureKey = keyof MemoryMeasures;

const PROCESS_KEYS = ["privateBytes", "workingSetBytes", "gpuLocalBytes", "gpuNonLocalBytes"] as const;

function gaugeBytes(memory: BenchMemory, name: string): number {
  return memory.gauges[name]?.bytes ?? 0;
}

function memoryMeasures(memory: BenchMemory): MemoryMeasures {
  return {
    privateBytes: memory.process?.privateBytes ?? null,
    workingSetBytes: memory.process?.workingSetBytes ?? null,
    gpuLocalBytes: memory.gpu?.localBytes ?? null,
    gpuNonLocalBytes: memory.gpu?.nonLocalBytes ?? null,
    creactGpuTextureBytes: gaugeBytes(memory, "glyphAtlases") + gaugeBytes(memory, "layerTargets"),
  };
}

function difference(value: number | null, base: number | null): number | null {
  return value === null || base === null ? null : value - base;
}

function subtractMeasures(value: MemoryMeasures, base: MemoryMeasures): MemoryMeasures {
  return {
    privateBytes: difference(value.privateBytes, base.privateBytes),
    workingSetBytes: difference(value.workingSetBytes, base.workingSetBytes),
    gpuLocalBytes: difference(value.gpuLocalBytes, base.gpuLocalBytes),
    gpuNonLocalBytes: difference(value.gpuNonLocalBytes, base.gpuNonLocalBytes),
    creactGpuTextureBytes: value.creactGpuTextureBytes - base.creactGpuTextureBytes,
  };
}

export function memoryRow(report: BenchReport): MemoryRow {
  const scene = report.scenes[0];
  if (!report.baseline || !scene) throw new Error("memory report needs a baseline and one scene");

  const baseline = memoryMeasures(report.baseline);
  const alive = memoryMeasures(scene.memory);
  const afterHostDestroyed = scene.afterHostDestroyed ? memoryMeasures(scene.afterHostDestroyed) : null;
  const afterSecondHostDestroyed = scene.afterSecondHostDestroyed ? memoryMeasures(scene.afterSecondHostDestroyed) : null;

  return {
    scene: scene.name,
    baseline,
    alive,
    added: subtractMeasures(alive, baseline),
    afterHostDestroyed,
    leftAfterHostDestroyed: afterHostDestroyed ? subtractMeasures(afterHostDestroyed, baseline) : null,
    grownBySecondHost: afterHostDestroyed && afterSecondHostDestroyed ? subtractMeasures(afterSecondHostDestroyed, afterHostDestroyed) : null,
  };
}

function median(values: readonly (number | null)[]): number | null {
  const known = values.filter((value): value is number => value !== null).sort((a, b) => a - b);
  if (known.length === 0) return null;

  const middle = Math.floor(known.length / 2);

  return known.length % 2 === 1 ? (known[middle] ?? null) : ((known[middle - 1] ?? 0) + (known[middle] ?? 0)) / 2;
}

export function medianBaseline(rows: readonly MemoryRow[]): MemoryMeasures {
  const pick = (key: MeasureKey) => median(rows.map((row) => row.baseline[key]));

  return {
    privateBytes: pick("privateBytes"),
    workingSetBytes: pick("workingSetBytes"),
    gpuLocalBytes: pick("gpuLocalBytes"),
    gpuNonLocalBytes: pick("gpuNonLocalBytes"),
    creactGpuTextureBytes: pick("creactGpuTextureBytes") ?? 0,
  };
}

export function addedMb(bytes: number | null): string {
  const text = megabytes(bytes);

  return bytes !== null && bytes >= 0 ? `+${text}` : text;
}

function gpuBytes(measures: MemoryMeasures | null): number | null {
  if (!measures || measures.gpuLocalBytes === null || measures.gpuNonLocalBytes === null) return null;

  return measures.gpuLocalBytes + measures.gpuNonLocalBytes;
}

function measuredCells(value: MemoryMeasures, added: MemoryMeasures): string[] {
  return PROCESS_KEYS.flatMap((key) => [megabytes(value[key]), addedMb(added[key])]);
}

function sceneCells(row: MemoryRow): string[] {
  return [
    row.scene,
    ...measuredCells(row.alive, row.added),
    megabytes(row.alive.creactGpuTextureBytes),
    addedMb(row.leftAfterHostDestroyed?.privateBytes ?? null),
    addedMb(gpuBytes(row.leftAfterHostDestroyed)),
    addedMb(row.grownBySecondHost?.privateBytes ?? null),
    addedMb(gpuBytes(row.grownBySecondHost)),
  ];
}

function baselineCells(baseline: MemoryMeasures): string[] {
  return ["baseline", ...measuredCells(baseline, subtractMeasures(baseline, baseline)), "-", "-", "-", "-", "-"];
}

const HEADER = [
  "scene",
  "private MB",
  "added",
  "working set MB",
  "added",
  "GPU local MB",
  "added",
  "GPU non-local MB",
  "added",
  "creact GPU textures MB",
  "private left after host",
  "GPU left after host",
  "private grown by 2nd host",
  "GPU grown by 2nd host",
];

export function memoryReport(driver: string, rows: readonly MemoryRow[]): MemoryReport {
  return {driver, baseline: medianBaseline(rows), scenes: rows};
}

export function formatMemoryReport(report: MemoryReport): string {
  const legend = [
    `memory added by creact, one process per scene, driver ${report.driver}`,
    "added = scene minus the baseline measured in the same process before the host was created",
    "baseline row = median over all processes; GPU local = dedicated VRAM segment,",
    "GPU non-local = shared system memory segment; left after host = still added after the host was destroyed",
    "grown by 2nd host = what a second host of the same scene added on top, after both were destroyed",
  ].join("\n");

  return `${legend}\n${formatGrid([HEADER, baselineCells(report.baseline), ...report.scenes.map(sceneCells)])}`;
}
