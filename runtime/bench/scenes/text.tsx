import {createRoot} from "@getcreact/creact";
import {useFrame} from "./shared/use-frame";
import "./shared/scenes.css";

const PARAGRAPHS = 40;
const FRAMES_PER_HIGHLIGHT = 4;

function Paragraph({index, hot, frame}: {index: number; hot: boolean; frame: number}) {
  return (
    <p className={hot ? "paragraph paragraph-hot" : "paragraph"}>
      Paragraph {index} wraps across the width of the stage so the line breaker has real work to do. <span className="strong">Bold words</span> sit next to{" "}
      <span className="serif">serif italics</span>, then <span className="mono">monospace_code({index})</span> and plain text again, with a counter that changes every frame:{" "}
      <span className="strong">{hot ? frame : index}</span>. More text follows so each paragraph takes several lines and the glyph atlas sees many distinct glyphs: ÄÖÜ àéîõü ß 0123456789.
    </p>
  );
}

function TextScene() {
  const frame = useFrame();
  const hot = Math.floor(frame / FRAMES_PER_HIGHLIGHT) % PARAGRAPHS;
  const paragraphs = [];
  for (let i = 0; i < PARAGRAPHS; i++) {
    paragraphs.push(<Paragraph key={i} index={i} hot={i === hot} frame={frame} />);
  }

  return <div className="scene">{paragraphs}</div>;
}

createRoot().render(<TextScene />);
