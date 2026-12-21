import {findShadercross, printShadercrossHelp} from "./shadercross.js";

export default function checkShadercross(env: NodeJS.ProcessEnv): number {
  const exe = findShadercross(env);
  if (exe) {
    console.log(`[creact] shadercross: ${exe}`);

    return 0;
  }

  console.error("[creact] SDL3 shadercross CLI not found.");
  console.error("[creact] Without it the SDL3 GPU backend compiles no shaders and every");
  console.error("[creact] pipeline self-disables at runtime: the window opens and stays blank.");
  console.error("");
  printShadercrossHelp(env);

  return 1;
}
