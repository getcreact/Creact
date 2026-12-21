import {formatGrid, kilobytes, megabytes, milliseconds, percentChange} from "./format.js";
import type {BenchMemory, BenchReport, BenchScene} from "./types.js";

function compareRow(label: string, base: number | null, top: number | null, show: (value: number | null) => string): string[] {
  return [label, show(base), show(top), percentChange(base, top)];
}

function sceneNamed(report: BenchReport, name: string): BenchScene | undefined {
  return report.scenes.find((scene) => scene.name === name);
}

function sceneNames(base: BenchReport, top: BenchReport): string[] {
  const names = base.scenes.map((scene) => scene.name);
  for (const scene of top.scenes) if (!names.includes(scene.name)) names.push(scene.name);

  return names;
}

function stageNames(base: BenchScene | undefined, top: BenchScene | undefined): string[] {
  const names = Object.keys(base?.stages ?? {});
  for (const name of Object.keys(top?.stages ?? {})) if (!names.includes(name)) names.push(name);

  return names;
}

function median(scene: BenchScene | undefined, stage: string): number | null {
  return scene?.stages[stage]?.median ?? null;
}

function p95(scene: BenchScene | undefined, stage: string): number | null {
  return scene?.stages[stage]?.p95 ?? null;
}

function privateBytes(memory: BenchMemory | null | undefined): number | null {
  return memory?.process?.privateBytes ?? null;
}

function jsHeapBytes(memory: BenchMemory | null | undefined): number | null {
  return memory?.jsHeap.usedBytes ?? null;
}

function compareFrameCost(base: BenchReport, top: BenchReport): string {
  const rows = [["scene / stage", "base median", "top median", "change", "base p95", "top p95", "change"]];
  for (const name of sceneNames(base, top)) {
    const baseScene = sceneNamed(base, name);
    const topScene = sceneNamed(top, name);
    for (const stage of stageNames(baseScene, topScene)) {
      rows.push([
        `${name} ${stage}`,
        milliseconds(median(baseScene, stage)),
        milliseconds(median(topScene, stage)),
        percentChange(median(baseScene, stage), median(topScene, stage)),
        milliseconds(p95(baseScene, stage)),
        milliseconds(p95(topScene, stage)),
        percentChange(p95(baseScene, stage), p95(topScene, stage)),
      ]);
    }
  }

  return `frame cost in ms\n${formatGrid(rows)}`;
}

function compareMemory(base: BenchReport, top: BenchReport): string {
  const rows = [["memory", "base MB", "top MB", "change"]];
  rows.push(compareRow("idle private", privateBytes(base.idle), privateBytes(top.idle), megabytes));
  for (const name of sceneNames(base, top)) {
    const baseMemory = sceneNamed(base, name)?.memory;
    const topMemory = sceneNamed(top, name)?.memory;
    rows.push(compareRow(`${name} private`, privateBytes(baseMemory), privateBytes(topMemory), megabytes));
    rows.push(compareRow(`${name} js heap`, jsHeapBytes(baseMemory), jsHeapBytes(topMemory), megabytes));
  }
  rows.push(compareRow("peak private", base.peak?.peakPrivateBytes ?? null, top.peak?.peakPrivateBytes ?? null, megabytes));
  rows.push(compareRow("peak working set", base.peak?.peakWorkingSetBytes ?? null, top.peak?.peakWorkingSetBytes ?? null, megabytes));

  return `\n${formatGrid(rows)}`;
}

function compareStartup(base: BenchReport, top: BenchReport): string {
  const baseStartup = base.startup;
  const topStartup = top.startup;
  const rows = [
    ["startup", "base", "top", "change"],
    compareRow("process to first frame ms", baseStartup?.processToFirstFrameMs ?? null, topStartup?.processToFirstFrameMs ?? null, milliseconds),
    compareRow("host to first frame ms", baseStartup?.hostToFirstFrameMs ?? null, topStartup?.hostToFirstFrameMs ?? null, milliseconds),
    compareRow("bundle eval ms", baseStartup?.bundleEvalMs ?? null, topStartup?.bundleEvalMs ?? null, milliseconds),
    compareRow("bundle KB", baseStartup?.bundleBytes ?? null, topStartup?.bundleBytes ?? null, kilobytes),
    compareRow("bundle gzip KB", baseStartup?.bundleGzipBytes ?? null, topStartup?.bundleGzipBytes ?? null, kilobytes),
  ];

  return `\n${formatGrid(rows)}`;
}

export default function compareReports(base: BenchReport, top: BenchReport): string {
  return compareFrameCost(base, top) + compareMemory(base, top) + compareStartup(base, top);
}
