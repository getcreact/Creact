export interface BenchSummary {
  median: number;
  p95: number;
}

export interface BenchProcessMemory {
  privateBytes: number;
  workingSetBytes: number;
  peakPrivateBytes: number;
  peakWorkingSetBytes: number;
}

export interface BenchGpuMemory {
  localBytes: number;
  nonLocalBytes: number;
}

export interface BenchGauge {
  count: number;
  bytes: number;
}

export interface BenchMemory {
  process: BenchProcessMemory | null;
  gpu?: BenchGpuMemory | null;
  jsHeap: {mallocBytes: number; usedBytes: number; objects: number};
  gauges: Record<string, BenchGauge>;
}

export interface BenchScene {
  name: string;
  frames: number;
  stages: Record<string, BenchSummary>;
  memory: BenchMemory;
  afterHostDestroyed?: BenchMemory | null;
  afterSecondHostDestroyed?: BenchMemory | null;
}

export interface BenchStartup {
  processToFirstFrameMs: number | null;
  hostToFirstFrameMs: number;
  bundleEvalMs: number;
  bundleBytes: number;
  bundleGzipBytes?: number;
}

export interface BenchReport {
  driver: string;
  warmup: number;
  frames: number;
  startup: BenchStartup | null;
  idle: BenchMemory | null;
  baseline?: BenchMemory | null;
  peak: BenchProcessMemory | null;
  scenes: BenchScene[];
}
