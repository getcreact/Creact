#!/usr/bin/env bun

import runPackageFiles from "../tools/package/files.js";

process.exit(runPackageFiles(process.argv.slice(2), process.cwd()));
