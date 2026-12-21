import {describe, expect, test} from "bun:test";
import {addedMb, formatMemoryReport, medianBaseline, memoryReport, memoryRow} from "../bench/memory.js";
import type {BenchMemory, BenchReport} from "../bench/types.js";

const MB = 1024 * 1024;

function memory(privateMb: number, gpuLocalMb: number | null, atlasMb = 0): BenchMemory {
  return {
    process: {
      privateBytes: privateMb * MB,
      workingSetBytes: 2 * privateMb * MB,
      peakPrivateBytes: 0,
      peakWorkingSetBytes: 0,
    },
    gpu: gpuLocalMb === null ? null : {localBytes: gpuLocalMb * MB, nonLocalBytes: MB},
    jsHeap: {mallocBytes: 0, usedBytes: 0, objects: 0},
    gauges: {glyphAtlases: {count: 1, bytes: atlasMb * MB}, layerTargets: {count: 0, bytes: 0}},
  };
}

function sceneReport(name: string, baselineMb: number, aliveMb: number): BenchReport {
  return {
    driver: "direct3d12",
    warmup: 1,
    frames: 1,
    startup: null,
    idle: null,
    baseline: memory(baselineMb, 100),
    peak: null,
    scenes: [
      {
        name,
        frames: 1,
        stages: {},
        memory: memory(aliveMb, 104, 4),
        afterHostDestroyed: memory(baselineMb + 1, 100),
        afterSecondHostDestroyed: memory(baselineMb + 3, 100),
      },
    ],
  };
}

describe("bench memory added by creact", () => {
  test("a row subtracts the baseline of its own process", () => {
    const row = memoryRow(sceneReport("text", 50, 80));

    expect(row.scene).toBe("text");
    expect(row.added.privateBytes).toBe(30 * MB);
    expect(row.added.workingSetBytes).toBe(60 * MB);
    expect(row.added.gpuLocalBytes).toBe(4 * MB);
    expect(row.added.gpuNonLocalBytes).toBe(0);
    expect(row.alive.creactGpuTextureBytes).toBe(4 * MB);
    expect(row.leftAfterHostDestroyed?.privateBytes).toBe(MB);
  });

  test("a second host of the same scene reports only what it added on top of the first", () => {
    const row = memoryRow(sceneReport("text", 50, 80));

    expect(row.grownBySecondHost?.privateBytes).toBe(2 * MB);
    expect(row.grownBySecondHost?.gpuLocalBytes).toBe(0);
  });

  test("a scene measured with one host has no second-host growth", () => {
    const report = sceneReport("text", 50, 80);
    const scene = report.scenes[0];
    if (scene) scene.afterSecondHostDestroyed = null;

    expect(memoryRow(report).grownBySecondHost).toBeNull();
  });

  test("an unmeasured gpu stays null instead of zero", () => {
    const report = sceneReport("text", 50, 80);
    for (const snapshot of [report.baseline, report.scenes[0]?.memory]) if (snapshot) snapshot.gpu = null;

    expect(memoryRow(report).added.gpuLocalBytes).toBeNull();
  });

  test("a report without a baseline is refused", () => {
    expect(() => memoryRow({...sceneReport("text", 1, 2), baseline: null})).toThrow();
  });

  test("the baseline row is the middle value of an odd number of processes", () => {
    const rows = [50, 70, 60].map((megabytes) => memoryRow(sceneReport("s", megabytes, megabytes + 10)));

    expect(medianBaseline(rows).privateBytes).toBe(60 * MB);
  });

  test("the baseline row averages the middle pair of an even number of processes", () => {
    const rows = [50, 70].map((megabytes) => memoryRow(sceneReport("s", megabytes, megabytes + 10)));

    expect(medianBaseline(rows).privateBytes).toBe(60 * MB);
  });

  test("added megabytes carry a plus", () => {
    expect(addedMb(MB)).toBe("+1.0");
  });

  test("zero added megabytes carry a plus", () => {
    expect(addedMb(0)).toBe("+0.0");
  });

  test("freed megabytes carry a minus", () => {
    expect(addedMb(-MB)).toBe("-1.0");
  });

  test("unmeasured megabytes are a dash", () => {
    expect(addedMb(null)).toBe("-");
  });

  test("the table has one row per scene under the baseline", () => {
    const text = formatMemoryReport(memoryReport("direct3d12", [memoryRow(sceneReport("text", 50, 80))]));

    expect(text).toContain("driver direct3d12");
    expect(text).toContain("GPU non-local = shared system memory segment");
    expect(text).toMatch(/baseline\s+50\.0\s+\+0\.0\s+100\.0\s+\+0\.0\s+100\.0\s+\+0\.0\s+1\.0\s+\+0\.0\s+-/);
    expect(text).toMatch(/text\s+80\.0\s+\+30\.0\s+160\.0\s+\+60\.0\s+104\.0\s+\+4\.0\s+1\.0\s+\+0\.0\s+4\.0\s+\+1\.0\s+\+0\.0\s+\+2\.0\s+\+0\.0/);
  });
});
