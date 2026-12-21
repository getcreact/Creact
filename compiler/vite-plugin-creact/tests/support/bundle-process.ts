import path from "node:path";

const RUN_BUNDLE = path.join(__dirname, "run-bundle.ts");

export interface CrBundleReport {
  probe: Record<string, unknown> | null;
  created: {type: string; props: Record<string, unknown>}[];
  updated: {handle: number; props: Record<string, unknown>}[];
  errors: string[];
  quiet: string[];
}

export async function runBundle(bundlePath: string, stylesPath?: string): Promise<CrBundleReport> {
  const inputs = stylesPath === undefined ? [bundlePath] : [bundlePath, stylesPath];
  const child = Bun.spawn([process.execPath, "run", RUN_BUNDLE, ...inputs], {
    stdout: "pipe",
    stderr: "pipe",
  });
  const [stdout, stderr, exitCode] = await Promise.all([new Response(child.stdout).text(), new Response(child.stderr).text(), child.exited]);
  if (exitCode !== 0) throw new Error(stderr);

  const reportLine = stdout.trim().split("\n").at(-1) ?? "";

  return JSON.parse(reportLine) as CrBundleReport;
}
