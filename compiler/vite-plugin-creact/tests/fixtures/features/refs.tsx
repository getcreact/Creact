import {createRoot, MockBridge} from "@getcreact/creact";
import {useEffect, useRef} from "react";

interface Measurable {
  tagName: string;
  getBoundingClientRect(): {width: number};
}

function Measured() {
  const box = useRef<Measurable | null>(null);
  useEffect(() => {
    const element = box.current;
    (globalThis as {__probe?: unknown}).__probe = {
      tagName: element?.tagName ?? null,
      width: element?.getBoundingClientRect().width ?? null,
    };
  }, []);

  return <div ref={box as never} />;
}

createRoot({bridge: new MockBridge()}).render(<Measured />);
