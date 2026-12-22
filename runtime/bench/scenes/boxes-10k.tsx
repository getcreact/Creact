import {createRoot} from "@getcreact/creact";
import {Boxes} from "./shared/boxes";

createRoot().render(<Boxes count={10000} />);
