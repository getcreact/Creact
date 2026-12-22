import {createRoot, MockBridge} from "@getcreact/creact";
import {useEffect, useState} from "react";

function Plain() {
  const [count, setCount] = useState(0);
  useEffect(() => {
    if (count < 2) setCount(count + 1);
    else (globalThis as {__probe?: unknown}).__probe = {count};
  }, [count]);

  return <div className={count > 1 ? "done" : "busy"}>{count}</div>;
}

createRoot({bridge: new MockBridge()}).render(<Plain />);
