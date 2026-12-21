#!/usr/bin/env bun

import runDoctor from "../tools/toolchain/doctor.js";

process.exit(runDoctor(process.env));
