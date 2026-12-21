#!/usr/bin/env bun

import runBench from "../tools/bench/run.js";

process.exit(await runBench(process.argv.slice(2)));
