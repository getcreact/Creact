import {createRoot} from "@getcreact/creact";
import "./shared/scenes.css";

const CARDS = 24;

function Card({index}: {index: number}) {
  const breathing = index % 3 === 0;

  return (
    <div className="card">
      <div className="card-banner" />
      <div className={breathing ? "card-group card-group-breathe" : "card-group"}>
        <div className="card-chip" />
      </div>
    </div>
  );
}

function EffectsScene() {
  const cards = [];
  for (let i = 0; i < CARDS; i++) cards.push(<Card key={i} index={i} />);

  return <div className="scene cards">{cards}</div>;
}

createRoot().render(<EffectsScene />);
