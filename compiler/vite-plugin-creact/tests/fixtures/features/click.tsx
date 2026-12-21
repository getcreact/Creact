import {createRoot, MockBridge} from "@getcreact/creact";
import {useEffect, useState} from "react";

function Counter() {
  const [clicks, setClicks] = useState(0);
  useEffect(() => {
    (globalThis as {__probe?: unknown}).__probe = {clicks};
  }, [clicks]);

  return <div onClick={() => setClicks(clicks + 1)} />;
}

createRoot({bridge: new MockBridge()}).render(<Counter />);
