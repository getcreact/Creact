export interface ShaderSource {
  readonly stage: "vert" | "frag";
  readonly name: string;
  readonly file: string;
}

export interface ShaderStep {
  readonly cmd: string;
  readonly args: readonly string[];
  readonly intermediate: string;
}

export interface ShaderTarget {
  readonly name: string;
  readonly failName: string;
  readonly outFile: string;
  readonly cmd: string;
  readonly args: readonly string[];
  readonly cwd?: string;
  readonly pre?: ShaderStep;
}
