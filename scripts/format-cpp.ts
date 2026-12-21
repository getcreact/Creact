#!/usr/bin/env bun

import runCppFormat from "../tools/format/cpp.js";

process.exit(runCppFormat(process.argv.slice(2)));
