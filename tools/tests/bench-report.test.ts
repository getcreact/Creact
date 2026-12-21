import {describe, expect, test} from "bun:test";
import compareReports from "../bench/report.js";
import type {BenchReport} from "../bench/types.js";

function report(frameMedian: number, privateBytes: number | null): BenchReport {
  const memory = {
    process:
      privateBytes === null
        ? null
        : {
            privateBytes,
            workingSetBytes: privateBytes,
            peakPrivateBytes: privateBytes,
            peakWorkingSetBytes: privateBytes,
          },
    jsHeap: {mallocBytes: 2097152, usedBytes: 1048576, objects: 100},
    gauges: {nodes: {count: 10, bytes: 1000}},
  };

  return {
    driver: "direct3d12",
    warmup: 1,
    frames: 2,
    startup: {
      processToFirstFrameMs: 100,
      hostToFirstFrameMs: 50,
      bundleEvalMs: 20,
      bundleBytes: 2048,
      bundleGzipBytes: 1024,
    },
    idle: memory,
    peak: memory.process,
    scenes: [
      {
        name: "boxes-1k",
        frames: 2,
        stages: {frame: {median: frameMedian, p95: frameMedian * 2}},
        memory,
      },
    ],
  };
}

describe("bench report comparison", () => {
  test("compare lists each scene stage with base, top and change", () => {
    const text = compareReports(report(4, 10485760), report(3, 12582912));

    expect(text).toContain("boxes-1k frame  4.00         3.00        -25.0%");
    expect(text).toContain("boxes-1k private");
    expect(text).toContain("+20.0%");
    expect(text).toContain("bundle gzip KB");
  });

  test("compare shows a dash where one side has no number", () => {
    const text = compareReports(report(4, null), report(4, 10485760));

    expect(text).toMatch(/idle private\s+-\s+10\.0\s+-/);
  });

  test("a scene only one side ran still gets rows", () => {
    const top = report(4, 1);
    const [scene] = top.scenes;
    if (!scene) throw new Error("the report has no scene");
    top.scenes.push({...scene, name: "effects"});

    expect(compareReports(report(4, 1), top)).toMatch(/effects frame\s+-\s+4\.00/);
  });
});
