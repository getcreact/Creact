#!/usr/bin/env bun

import checkShadercross from "../tools/shaders/check.js";

process.exit(checkShadercross(process.env));
