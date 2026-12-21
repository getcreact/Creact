import capabilitiesFiles from "./capabilities/files.js";
import type {GenerateTarget} from "./types.js";
import intlFiles from "./intl/files.js";
import ringFixtureFiles from "./ring-fixtures/files.js";
import wireFiles from "./wire/files.js";

export const TARGETS: readonly GenerateTarget[] = [
  {name: "wire", source: "tools/generate/wire/vocabulary.ts", files: wireFiles},
  {name: "capabilities", source: "the runtime's C++ style tables", files: capabilitiesFiles},
  {name: "ring-fixtures", source: "the runtime-js command ring encoder", files: ringFixtureFiles},
  {name: "intl", source: "Node's ICU data", files: intlFiles},
];
