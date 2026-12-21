import {isWindows, onPath} from "../system/process.js";
import {toolVersion} from "../system/version.js";
import {type Check, pass, warn} from "./check.js";

const LABEL = "ninja (optional)";

export default function checkGenerator(env: NodeJS.ProcessEnv): Check {
  const ninja = onPath("ninja", env);
  if (ninja) return pass(LABEL, toolVersion(ninja)?.raw ?? "found", false);

  if (isWindows) return warn(LABEL, "not found, falling back to the MSBuild generator", []);

  if (onPath("make", env)) {
    return warn(LABEL, "not found, falling back to make", ["brew/apt install ninja for faster builds"]);
  }

  return warn(LABEL, "no ninja and no make found", ["Install ninja: brew install ninja / sudo apt-get install ninja-build"]);
}
