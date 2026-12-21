import {describe, expect, test} from "bun:test";

import {ANCESTOR_TABLE} from "./support/ancestor-table.js";
import {handleById} from "./support/registered-nodes.js";
import {box, callCount, installStyleTablePage, propsSentSince, reloadStyleTable, renderTree} from "./support/style-table-page.js";

const page = installStyleTablePage(ANCESTOR_TABLE);

const hoverGroup = () => box({id: "group", className: "group"}, box({id: "label", className: "label"}));

describe("hover states that rules depend on", () => {
  test("a table reload that adds a hover variant makes mounted nodes react to hover", async () => {
    await renderTree(box({id: "tip", className: "tip"}));
    reloadStyleTable({...ANCESTOR_TABLE, "tip:hover": {opacity: 0.5}});
    const from = callCount();

    page.input.send(handleById("tip"), {type: "pointerEnter"});

    expect(propsSentSince(handleById("tip"), from)).toEqual([{opacity: 0.5}]);
  });

  test("a hovered node whose className gains a hover variant shows it", async () => {
    await renderTree(box({id: "tip", className: "tip"}));
    page.input.send(handleById("tip"), {type: "pointerEnter"});
    const from = callCount();

    await renderTree(box({id: "tip", className: "btn"}));

    expect(propsSentSince(handleById("tip"), from)).toEqual([{opacity: 0.5}]);
  });

  test("the descendant starts with the rule for an unhovered ancestor", async () => {
    await renderTree(hoverGroup());

    expect(page.engine.createdProps(handleById("label")).color).toBe("#111111");
  });

  test("hovering the ancestor restyles the descendant that watches it", async () => {
    await renderTree(hoverGroup());
    const from = callCount();

    page.input.send(handleById("group"), {type: "pointerEnter"});

    expect(propsSentSince(handleById("label"), from)).toEqual([{color: "#eeeeee"}]);
  });

  test("leaving the ancestor restores the descendant's plain rule", async () => {
    await renderTree(hoverGroup());
    page.input.send(handleById("group"), {type: "pointerEnter"});
    const from = callCount();

    page.input.send(handleById("group"), {type: "pointerLeave"});

    expect(propsSentSince(handleById("label"), from)).toEqual([{color: "#111111"}]);
  });

  test("hovering an unrelated element does not restyle the watcher", async () => {
    await renderTree(box({}, box({id: "btn", className: "btn"}), box({id: "label", className: "label"})));
    const from = callCount();

    page.input.send(handleById("btn"), {type: "pointerEnter"});

    expect(propsSentSince(handleById("label"), from)).toEqual([]);
  });

  test("a descendant rule on a hover variant applies on the element's own hover", async () => {
    await renderTree(box({className: "p"}, box({id: "link", className: "link"})));
    const from = callCount();

    page.input.send(handleById("link"), {type: "pointerEnter"});

    expect(propsSentSince(handleById("link"), from)).toEqual([{opacity: 0.25}]);
  });

  test("a descendant rule on a hover variant clears when the element is left", async () => {
    await renderTree(box({className: "p"}, box({id: "link", className: "link"})));
    page.input.send(handleById("link"), {type: "pointerEnter"});
    const from = callCount();

    page.input.send(handleById("link"), {type: "pointerLeave"});

    expect(propsSentSince(handleById("link"), from)).toEqual([{opacity: null}]);
  });
});

describe("hover states survive a re-render with unchanged props", () => {
  test("a hovered ancestor's descendant is not restyled by the re-render", async () => {
    await renderTree(hoverGroup());
    page.input.send(handleById("group"), {type: "pointerEnter"});
    const from = callCount();

    await renderTree(hoverGroup());

    expect(propsSentSince(handleById("label"), from)).toEqual([]);
  });

  test("leaving the ancestor after the re-render still restores the descendant", async () => {
    await renderTree(hoverGroup());
    page.input.send(handleById("group"), {type: "pointerEnter"});
    await renderTree(hoverGroup());
    const from = callCount();

    page.input.send(handleById("group"), {type: "pointerLeave"});

    expect(propsSentSince(handleById("label"), from)).toEqual([{color: "#111111"}]);
  });

  test("a hovered element is not restyled by the re-render", async () => {
    await renderTree(box({id: "btn", className: "btn"}));
    page.input.send(handleById("btn"), {type: "pointerEnter"});
    const from = callCount();

    await renderTree(box({id: "btn", className: "btn"}));

    expect(propsSentSince(handleById("btn"), from)).toEqual([]);
  });

  test("a hovered element drops its hover style on leave after the re-render", async () => {
    await renderTree(box({id: "btn", className: "btn"}));
    page.input.send(handleById("btn"), {type: "pointerEnter"});
    await renderTree(box({id: "btn", className: "btn"}));
    const from = callCount();

    page.input.send(handleById("btn"), {type: "pointerLeave"});

    expect(propsSentSince(handleById("btn"), from)).toEqual([{opacity: null}]);
  });
});
