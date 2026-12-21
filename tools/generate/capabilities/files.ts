import {repoRoot} from "../../system/process.js";
import type {GeneratedFile} from "../types.js";
import {capabilitiesTs, readNativeCapabilities} from "./native-capabilities.js";

const OUTPUTS = ["compiler/vite-plugin-creact/src/emit/native-capabilities.ts", "compiler/runtime-js/src/reconciler/style/native-capabilities.ts"];

export default function capabilitiesFiles(): GeneratedFile[] {
  const content = capabilitiesTs(readNativeCapabilities(repoRoot));

  return OUTPUTS.map((path) => ({path, content}));
}
