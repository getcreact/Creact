import {existsSync} from "node:fs";
import {join} from "node:path";
import {capture, onPath} from "../system/process.js";

interface VisualStudio {
  readonly path: string;
  readonly version: string;
}

const VC_TOOLS_COMPONENT = "Microsoft.VisualStudio.Component.VC.Tools.x86.x64";

function findVswhere(env: NodeJS.ProcessEnv): string | null {
  const programFiles = env["ProgramFiles(x86)"] ?? env.ProgramFiles;
  if (programFiles) {
    const bundled = join(programFiles, "Microsoft Visual Studio", "Installer", "vswhere.exe");
    if (existsSync(bundled)) return bundled;
  }

  return onPath("vswhere", env);
}

function vswhereProperty(vswhere: string, property: string): string {
  const args = ["-latest", "-products", "*", "-requires", VC_TOOLS_COMPONENT, "-property", property];

  return capture(vswhere, args).stdout.split("\n")[0]?.trim() ?? "";
}

export default function probeVisualStudio(env: NodeJS.ProcessEnv): VisualStudio | null {
  const vswhere = findVswhere(env);
  if (!vswhere) return null;

  const path = vswhereProperty(vswhere, "installationPath");
  if (!path) return null;

  return {path, version: vswhereProperty(vswhere, "catalog_productDisplayVersion")};
}
