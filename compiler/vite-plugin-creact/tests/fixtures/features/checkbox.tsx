import {createRoot, MockBridge} from "creact";
import {useEffect} from "react";

function Agreement() {
  useEffect(() => {
    (globalThis as {__probe?: unknown}).__probe = {mounted: true};
  }, []);

  return <input type="checkbox" defaultChecked />;
}

createRoot({bridge: new MockBridge()}).render(<Agreement />);
