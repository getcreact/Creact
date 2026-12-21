import {useEffect, useState} from "react";

export function useFrame(): number {
  const [frame, setFrame] = useState(0);

  useEffect(() => {
    let id = 0;
    const step = (): void => {
      setFrame((f) => f + 1);
      id = requestAnimationFrame(step);
    };
    id = requestAnimationFrame(step);

    return () => cancelAnimationFrame(id);
  }, []);

  return frame;
}
