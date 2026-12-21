#!/usr/bin/env bun

import runGenerate from "../tools/generate/run.js";

process.exit(await runGenerate(process.argv.slice(2)));
