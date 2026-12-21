import {createRoot} from "@getcreact/creact";
import {useFrame} from "./shared/use-frame";
import "./shared/scenes.css";

const MOVERS = 50;
const FRAMES_PER_FLIP = 20;

function TransitionsScene() {
  const frame = useFrame();
  const flipped = Math.floor(frame / FRAMES_PER_FLIP) % 2 === 1;
  const movers = [];
  for (let i = 0; i < MOVERS; i++) {
    const pulsing = i % 2 === 0;
    const classes = ["mover", pulsing ? "pulse" : "", flipped && !pulsing ? "mover-flipped" : ""];
    movers.push(<div key={i} className={classes.join(" ").trim()} />);
  }

  return <div className="scene movers">{movers}</div>;
}

createRoot().render(<TransitionsScene />);
