import {describe, expect, test} from "bun:test";

import {createAccumulator} from "./support/extract";
import {captureLogger} from "./support/logger";

function ingested(css: string) {
  const lines: string[] = [];
  const accumulator = createAccumulator();
  accumulator.setLogger(captureLogger((level, message) => lines.push(`${level}: ${message}`)));
  accumulator.ingest(css, "test.css");
  const table = accumulator.snapshot();
  const summary = accumulator.flushSummary();

  return {accumulator, table, summary, lines};
}

describe("flushSummary", () => {
  test("each unsupported property is reported, then the drops are summarized once", () => {
    const {lines, summary} = ingested(`.a { filter: url(#f); }
       .b { box-shadow: 0 0 4px currentColor; }
       .c { color: #112233; }`);

    expect(summary).toBe("dropped 2 unsupported features (1 shadows, 1 filters)");
    expect(lines).toEqual([
      "warn: [creact] test.css:1:6  .a { filter: url(#f) }  dropped: filter: url() filters are not supported [filter]",
      "warn: [creact] test.css:2:13  .b { box-shadow: 0 0 4px currentColor }  dropped: box-shadow: shadow color: currentColor is not supported [shadow]",
      "warn: [creact] dropped 2 unsupported features (1 shadows, 1 filters)",
    ]);
  });

  test("a second call returns null", () => {
    const {accumulator} = ingested(`.a { filter: url(#f); }`);

    expect(accumulator.flushSummary()).toBeNull();
  });

  test("a sheet without drops gives no summary", () => {
    expect(ingested(`.a { color: #fff; }`).summary).toBeNull();
  });
});

describe("unsupported properties are reported, not silently swallowed", () => {
  test("a property creact has no emitter for is dropped by name and counted", () => {
    const {table, summary, lines} = ingested(`.a { color: red; mask-type: alpha; }`);

    expect(table.a).toEqual({color: "#ff0000"});
    expect(lines[0]).toBe("warn: [creact] test.css:1:18  .a { mask-type: alpha }  dropped: mask-type is not supported [unsupported-prop]");
    expect(summary).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });

  test("a property lightningcss classifies as custom is counted", () => {
    expect(ingested(`.a { scroll-snap-type: x mandatory; }`).summary).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });

  test("real custom properties are variables, not drops", () => {
    expect(ingested(`.a { --brand: #fff; color: var(--brand); }`).summary).toBeNull();
  });

  test("timing longhands are emitted one key each, including the play state", () => {
    const {table, summary} = ingested(`.a {
      transition-property: color;
      transition-duration: 1s;
      animation-name: spin;
      animation-iteration-count: 2;
      animation-play-state: paused;
    }`);

    expect(table.a).toEqual({
      transitionProperty: "color",
      transitionDuration: "1s",
      animationName: "spin",
      animationIterationCount: "2",
      animationPlayState: "paused",
    });
    expect(summary).toBeNull();
  });
});
