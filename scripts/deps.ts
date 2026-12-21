#!/usr/bin/env bun

import runDeps from "../tools/deps/command.js";

process.exit(await runDeps(process.argv.slice(2)));
