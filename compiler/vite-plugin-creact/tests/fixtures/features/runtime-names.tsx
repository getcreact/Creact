import {createRoot, MockBridge} from "@getcreact/creact";
import {createElement, useEffect} from "react";

const fromServer = {tag: ["dia", "log"].join(""), handler: ["on", "Click"].join(""), slot: "r" + "ef"};

function Remote() {
  useEffect(() => {
    (globalThis as {__probe?: unknown}).__probe = {mounted: true};
  }, []);

  return createElement(
    fromServer.tag,
    null,
    createElement("box", {[fromServer.handler]: () => {}}),
    createElement("box", {[fromServer.slot]: () => {}}),
  );
}

createRoot({bridge: new MockBridge()}).render(<Remote />);
