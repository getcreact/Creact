import {useBridge} from "@getcreact/creact";
import "./App.css";

export default function App() {
  const bridge = useBridge();

  return (
    <box className="root">
      <text className="title">creact</text>
      <box className="button" onClick={() => bridge.dispatch({type: "fixture/tap"})}>
        <text className="button-label">tap</text>
      </box>
    </box>
  );
}
