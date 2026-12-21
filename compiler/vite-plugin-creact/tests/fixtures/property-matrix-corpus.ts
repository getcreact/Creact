export const MATRIX_PROPS: readonly string[] = `width height min-width min-height max-width max-height
padding padding-top padding-right padding-bottom padding-left
margin margin-top margin-right margin-bottom margin-left inset
top right bottom left aspect-ratio display position
flex flex-grow flex-shrink flex-basis flex-direction flex-wrap
align-items align-self align-content justify-content justify-self justify-items
gap row-gap column-gap background-color color opacity
border-color border-width border-radius border-style
border-top-width border-right-width border-bottom-width border-left-width
border-top-color border-right-color border-bottom-color border-left-color
appearance font-family font-size font-weight font-style line-height
letter-spacing text-align text-transform text-decoration text-decoration-line
text-decoration-color white-space word-break overflow overflow-x overflow-y
overflow-wrap pointer-events cursor user-select visibility box-sizing
vertical-align z-index outline-style outline-width outline-color outline-offset
object-fit object-position tab-size transition animation
transition-property transition-duration transition-delay transition-timing-function
animation-name animation-duration animation-delay animation-timing-function
animation-iteration-count animation-direction animation-fill-mode animation-play-state
grid grid-template grid-template-columns grid-template-rows grid-template-areas
grid-auto-columns grid-auto-rows grid-auto-flow grid-column grid-column-start
grid-column-end grid-row grid-row-start grid-row-end grid-area
place-items place-content place-self
background-image box-shadow text-shadow transform filter backdrop-filter
transform-origin float content direction text-overflow padding-x margin-y`
  .split(/\s+/)
  .filter(Boolean);

export const MATRIX_VALUES: readonly string[] = [
  "0",
  "1",
  "2",
  "10px",
  "-4px",
  "1.5rem",
  "2em",
  "50%",
  "auto",
  "none",
  "inherit",
  "initial",
  "normal",
  "center",
  "1 1 auto",
  "10px 20px",
  "10px 20px 30px 40px",
  "#ff0000",
  "rgba(1,2,3,.4)",
  "hsl(10 20% 30%)",
  "currentColor",
  "1s",
  "200ms",
  "ease-in-out",
  "infinite",
  "1fr",
  "calc(100% - 4px)",
  "clamp(1px, 2vw, 3px)",
  "min(1px, 2vw)",
  "10vh",
  "12pt",
  "1e2px",
  "var(--x)",
  "var(--x, 4px)",
  "var(--cr-runtime-a)",
  "var(--cr-runtime-a, #00ff00)",
  "translate(1px,2px)",
  "rotate(3deg)",
  "scale(2)",
  "matrix(1,2,3,4,5,6)",
  "linear-gradient(90deg,#f00,#00f)",
  "radial-gradient(circle at 50% 50%,#f00,#00f)",
  "drop-shadow(0 0 1px #000)",
  "blur(2px)",
  "0 1px 2px #000",
  "inset 0 0 1px #000",
  "0 0 0 1px red, 0 0 0 2px blue",
  "spin 1s linear infinite",
  "color 1s",
  '"Inter", sans-serif',
  "uppercase",
  "break-word",
  "hidden",
  "scroll",
  "sticky",
  "flex",
  "grid",
  "inline-flex",
  "border-box",
  "pointer",
  "16 / 9",
  "0.5",
  "700",
  "bold",
];

export const MATRIX_PRELUDE = `:root{--x:7px;--cr-runtime-a:#abcdef;}`;
