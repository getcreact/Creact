#!/usr/bin/env bun

import buildShaders from "../tools/shaders/build.js";

process.exit(buildShaders(process.argv.slice(2), process.env));
