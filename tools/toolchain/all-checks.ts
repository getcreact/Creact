import type {Check} from "./check.js";
import {checkCMake} from "./cmake.js";
import checkCompiler from "./compiler.js";
import checkGenerator from "./generator.js";
import {checkBun, checkNode} from "./runtimes.js";
import checkShaderCompilers from "./shaders.js";

export default function allChecks(env: NodeJS.ProcessEnv): Check[] {
  return [checkBun(), checkNode(env), checkCMake([], env), checkCompiler(env), checkGenerator(env), checkShaderCompilers(env)];
}
