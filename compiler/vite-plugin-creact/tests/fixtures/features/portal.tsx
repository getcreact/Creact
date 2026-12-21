import {createPortal} from "react-dom";
import {createRoot, MockBridge} from "@getcreact/creact";
import {useEffect} from "react";

function Layered() {
  useEffect(() => {
    (globalThis as {__probe?: unknown}).__probe = {mounted: true};
  }, []);

  return <div>{createPortal(<p>on top</p>, null)}</div>;
}

createRoot({bridge: new MockBridge()}).render(<Layered />);
