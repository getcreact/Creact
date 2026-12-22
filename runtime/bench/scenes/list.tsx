import {createRoot} from "@getcreact/creact";
import "./shared/scenes.css";

const ROWS = 1000;

function Row({index}: {index: number}) {
  return (
    <div className="row">
      <div className="row-avatar" />
      <span className="row-label">Row {index}: a list item with a title</span>
      <span className="row-meta">{index % 60} min ago</span>
    </div>
  );
}

function ListScene() {
  const rows = [];
  for (let i = 0; i < ROWS; i++) rows.push(<Row key={i} index={i} />);

  return <div className="list">{rows}</div>;
}

createRoot().render(<ListScene />);
