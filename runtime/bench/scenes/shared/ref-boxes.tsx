import {memo, useRef} from "react";
import {useFrame} from "./use-frame";
import "./scenes.css";

const LIT_SHARE = 10;

const RefBox = memo(function RefBox({lit}: {lit: boolean}) {
  const ref = useRef(null);
  return <div ref={ref} className={lit ? "box box-lit" : "box"} />;
});

export function RefBoxes({count}: {count: number}) {
  const frame = useFrame();
  const litCount = Math.max(1, Math.floor(count / LIT_SHARE));
  const start = (frame * litCount) % count;
  const boxes = [];
  for (let i = 0; i < count; i++) {
    const lit = (i - start + count) % count < litCount;
    boxes.push(<RefBox key={i} lit={lit} />);
  }

  return <div className="boxes">{boxes}</div>;
}
