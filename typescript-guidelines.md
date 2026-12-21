# TypeScript guidelines

These rules cover the TypeScript in `compiler/runtime-js`, `compiler/vite-plugin-creact`, `tools` and `scripts`. Biome handles formatting, so run `bun run check` before you push.

## Naming

### Enums use PascalCase

Name the enum and its members in PascalCase. Use an enum when your own code picks from a closed set of values. Strings that a web spec defines, such as `Intl` options, stay string unions.

```typescript
// Good
enum Modifier {
  Shift = 1,
  Ctrl = 2,
  Alt = 4,
}

// Bad
const MOD_SHIFT = 1;
const MOD_CTRL = 2;
enum modifier { SHIFT = 1, ctrl = 2 }
```

### One enum per idea

Split enums by the thing they describe. One enum that mixes several sets is hard to read and hard to type against.

```typescript
// Good
enum EventPhase { None, Capturing, AtTarget, Bubbling }
enum PointerButton { Primary, Middle, Secondary }

// Bad
enum EventValues { PhaseNone, PhaseCapturing, ButtonPrimary, ButtonMiddle }
```

### Small functions with explicit names

A function does one thing, and its name says what that thing is. Someone who reads JavaScript, PHP or Rails should follow it without knowing the internals. Write the word out instead of abbreviating it.

```typescript
// Good
export function optionValue(args: readonly string[], name: string): string | undefined {
  const index = args.indexOf(`--${name}`);
  return index >= 0 ? args[index + 1] : undefined;
}

// Bad
export function opt(a: string[], n: string) {
  const idx = a.indexOf(`--${n}`);
  return idx >= 0 ? a[idx + 1] : undefined;
}
```

### Names describe the code

No `helper`, `utils`, `misc`, `new`, `v2`, `temp` or `old` in file, folder or identifier names. Names say what the code does, not how it came to be.

```typescript
// Good
// tools/common/version.ts
export function parseVersion(text: string): CrVersion { ... }

// Bad
// tools/common/utils.ts
export function parseVersionNew(text: string): CrVersion { ... }
export function handleTheThingWeFixedEarlier(): void { ... }
```

## Comments and leftovers

### No comments in code

The code and its names explain themselves. Tool directives are the only exception: `biome-ignore` with a reason, `@ts-expect-error` in tests and `@jsxImportSource`.

```typescript
// Good
export function totalWidth(boxes: readonly CrSize[]): number {
  return boxes.reduce((total, box) => total + box.w, 0);
}

// Bad
// Sum up all widths
export function totalWidth(boxes: readonly CrSize[]): number {
  // loop through the boxes
  return boxes.reduce((total, box) => total + box.w, 0);
}
```

Special cases are allowed. A function name like "totalWidthButForAndroid" makes no sense. 
```
export function totalWidth(boxes: readonly CrSize[]): number {
 
  if(isAndroid) {
     // (Fictional reason) Android does not support a 0 in the 2nd param of reduce
     
     return boxes.reduce((total, box) => total + box.w, 1);
  }
  
  return boxes.reduce((total, box) => total + box.w, 0);
}
```

### Leave nothing behind

No `TODO`, `FIXME` or `HACK`. No commented-out code, no stray `console.log` or `debugger`, no emoji. CLI output in `tools/` is fine, since printing is its job.

```typescript
// Good
export function flushQueue(queue: CrQueue): void {
  queue.flush();
}

// Bad
export function flushQueue(queue: CrQueue): void {
  console.log("flushing", queue);
  // queue.flushOld();
  queue.flush(); // TODO: batch this
}
```

## Exports and imports

### Export in front of the declaration

Put `export` on the declaration itself. No `export {}` list at the end of the file.

```typescript
// Good
export function inspect(value: unknown): string { ... }

// Bad
function inspect(value: unknown): string { ... }

export {inspect};
```

### Default export for a single-function file

When a file holds one function and will stay that way, export it as the default. Files with more than one export use named exports only.

```typescript
// Good
export default function runDoctor(): number { ... }

// Bad
export function runDoctor(): number { ... }
```

### Import from the file that declares it

Import from the specific file, not from an `index.ts` that re-exports it. A package's public entry points (`src/index.ts`, `react-dom/index.ts` and the other paths in `package.json` `exports`) exist for users of the package. Code inside the package does not import through them.

```typescript
// Good
import {setFocus} from "../../native-api/focus.js";
import type {CrStyleNode} from "./style/types.js";

// Bad
import {setFocus} from "../../native-api/index.js";
import type {CrStyleNode} from "./style/index.js";
```

## Files

### Small files with one purpose

Aim for under 200 lines. When a file grows past that, split it by what the parts do. Generated data tables are the exception.

```text
Good
reconciler/style/types.ts
reconciler/style/cascade.ts
reconciler/style/invalidation.ts

Bad
reconciler/style.ts   (900 lines of types, cascade and invalidation)
```

### Types live in their own file

Interfaces, types and enums that more than one file uses go in a `types.ts` next to the code that uses them. A file then holds either logic or shapes.

```typescript
// Good
// web/types.ts
export interface CrPoint {
  x: number;
  y: number;
}

// web/input/pointer.ts
import type {CrPoint} from "../types.js";

// Bad
// web/input/pointer.ts
export interface CrPoint { x: number; y: number; }
export function pointerPosition(...) { ... }
```

### Pass values in, don't reach for globals

A function gets what it needs through its parameters. Read `process.argv`, `process.env` or `globalThis` once at the entry point and pass the value down. That keeps the function testable without patching globals.

```typescript
// Good
export function flag(args: readonly string[], name: string): boolean {
  return args.includes(`--${name}`);
}

// scripts/doctor.ts
flag(process.argv.slice(2), "strict");

// Bad
export function flag(name: string): boolean {
  return process.argv.includes(`--${name}`);
}
```

### Keep logic apart from wiring

Wiring connects things: CLI entry points, Vite plugin hooks, installing globals, registering listeners. Logic computes a result from its inputs. Keep them in separate functions, so the logic can be tested without the wiring.

```typescript
// Good
export function shaderJobs(sources: readonly string[], formats: readonly CrShaderFormat[]): CrShaderJob[] { ... }

export default function buildShaders(args: readonly string[]): number {
  const jobs = shaderJobs(findSources(args), formatsFor(args));
  return runJobs(jobs);
}

// Bad
export default function buildShaders(): number {
  for (const file of readdirSync("shaders")) {
    if (process.argv.includes("--metal")) { ... }
  }
}
```

## Types

### No `any`

Use a real type, a generic or `unknown`, and narrow `unknown` before you use it.

```typescript
// Good
export function textOf(value: unknown): string {
  return typeof value === "string" ? value : String(value);
}

export function first<T>(items: readonly T[]): T | undefined {
  return items[0];
}

// Bad
export function textOf(value: any): any {
  return value;
}
```

### `readonly` for data you don't change

Mark properties and array parameters `readonly` when the code never writes to them.

```typescript
// Good
export interface CrSelectionRange {
  readonly start: number;
  readonly end: number;
}

export function sum(values: readonly number[]): number { ... }

// Bad
export function sum(values: number[]): number { ... }
```

### Check for null, don't assert it

Handle the missing case with `?.`, `??` or an early return. Don't silence the compiler with `!`.

```typescript
// Good
const target = path[0];
if (target === undefined) return;
runListeners(target, event);

// Bad
runListeners(path[0]!, event);
```

### Typed errors

Throw a named error class when a caller needs to tell that failure apart from others. In `catch`, narrow the error with `instanceof` before you use it.

```typescript
// Good
export class RingOverflowError extends Error {}

try {
  encodeCommands(ring, commands);
} catch (error) {
  if (!(error instanceof RingOverflowError)) throw error;
  growRing(ring);
}

// Bad
throw new Error("overflow");

try {
  encodeCommands(ring, commands);
} catch (e: any) {
  if (e.message === "overflow") growRing(ring);
}
```

### Write TypeScript

New code is `.ts` or `.tsx`, not `.js` or `.mjs`.

## Where code lives

### Packages hold `src/` and `tests/`

A package under `compiler/` holds its config files (`package.json`, `tsconfig*.json`, `README.md`) plus `src/` and `tests/`. Nothing else.

```text
Good
compiler/vite-plugin-creact/src/
compiler/vite-plugin-creact/tests/

Bad
compiler/vite-plugin-creact/scripts/gen.ts
compiler/vite-plugin-creact/lib/
```

### Tools live in `tools/`

Build, setup, codegen and benchmark code goes in `tools/<area>/`, grouped by what it does (`tools/shaders`, `tools/generate`).

### `scripts/` holds thin entry points

A file in `scripts/` is a few lines: import one function from `tools/`, run it with the CLI arguments, exit with its result. The logic stays in `tools/`.

```typescript
// Good
#!/usr/bin/env bun

import runDoctor from "../tools/toolchain/doctor.js";

process.exit(runDoctor(process.argv.slice(2)));

// Bad
#!/usr/bin/env bun

import {execSync} from "node:child_process";

const version = execSync("cmake --version").toString();
if (!version.includes("3.")) { ... }
```

## Tests

### Run with `bun test`

Tests use `bun:test`. `bun run test` at the root runs every suite.

```typescript
// Good
import {describe, expect, test} from "bun:test";

// Bad
import {describe, expect, it} from "vitest";
```

### Where tests go

Package tests live in that package's `tests/`, tool tests in `tools/tests/`. Name each file after the code it covers, as `<name>.test.ts` (`.test.tsx` when it renders JSX). Shared test code goes in `tests/support/` and input files in `tests/fixtures/`.

```text
Good
compiler/runtime-js/src/reconciler/wire/command-ring.ts
compiler/runtime-js/tests/command-ring.test.ts

Bad
compiler/runtime-js/src/reconciler/wire/command-ring.spec.ts
compiler/runtime-js/tests/misc.test.ts
```

### Test the file, not the barrel

A test imports the exact file it covers, like the code does.

```typescript
// Good
import {positionals} from "../common/args.js";

// Bad
import {positionals} from "../common/index.js";
```

### One behavior per test

Each `test` checks one behavior, and its name says what that behavior is.

```typescript
// Good
test("drops the value that follows a value option", () => { ... });

// Bad
test("args work", () => { ... });
```
