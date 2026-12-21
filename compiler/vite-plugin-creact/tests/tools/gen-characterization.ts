import {join} from "node:path";

import {CORPUS} from "../fixtures/characterization-corpus";
import {characterize} from "../support/characterize";
import {writeFormatted} from "./write-formatted";

const characterizations: Record<string, unknown> = {};
for (const [name, css] of Object.entries(CORPUS)) characterizations[name] = characterize(name, css);

writeFormatted(join(import.meta.dir, "..", "fixtures", "characterization-expected.json"), JSON.stringify(characterizations, null, 2));
