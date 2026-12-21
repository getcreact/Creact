#!/usr/bin/env bun

import runSetup from "../tools/setup/setup.js";

process.exit(runSetup(process.argv.slice(2), process.env));
