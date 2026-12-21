export const CORPUS: Readonly<Record<string, string>> = {
  boxModel: `
    .sizing {
      width: 320px;
      height: 50%;
      min-width: 4rem;
      min-height: auto;
      max-width: 100vw;
      max-height: 50vh;
      aspect-ratio: 16 / 9;
    }
    .pad-one { padding: 8px; }
    .pad-two { padding: 12px 20px; }
    .pad-three { padding: 1px 2px 3px; }
    .pad-four { padding: 12px 8px 4px 16px; }
    .mar-one { margin: 2em; }
    .mar-two { margin: 0 auto; }
    .mar-long { margin-top: 1px; margin-right: 2px; margin-bottom: 3px; margin-left: 4px; }
    .pad-long { padding-top: 1pt; padding-right: 1pc; padding-bottom: 1in; padding-left: 1cm; }
    .inset-all { inset: 4px; }
    .inset-four { inset: 1px 2px 3px 4px; }
    .offsets { position: absolute; top: 0; right: 10%; bottom: 5px; left: -3px; }
    .box { box-sizing: border-box; }
    .units-odd { width: 1mm; height: 1Q; max-width: 10vmin; min-width: 10vmax; }
  `,

  borders: `
    .bw { border-width: 2px; }
    .bw-long {
      border-top-width: 1px;
      border-right-width: 2px;
      border-bottom-width: 3px;
      border-left-width: 4px;
    }
    .br-one { border-radius: 8px; }
    .br-four { border-radius: 1px 2px 3px 4px; }
    .br-pct { border-radius: 50%; }
    .bc-one { border-color: #ff0000; }
    .bc-four { border-color: #f00 #0f0 #00f #ff0; }
    .bc-long {
      border-top-color: red;
      border-right-color: green;
      border-bottom-color: blue;
      border-left-color: yellow;
    }
    .bstyle { border-style: dashed; }
    .outline {
      outline-style: solid;
      outline-width: 3px;
      outline-color: #abcdef;
      outline-offset: 2px;
    }
  `,

  flex: `
    .row {
      display: flex;
      flex-direction: row;
      flex-wrap: wrap;
      justify-content: space-between;
      align-items: flex-start;
      align-content: flex-end;
      gap: 16px;
    }
    .col {
      display: inline-flex;
      flex-direction: column-reverse;
      align-self: flex-end;
      justify-self: center;
      justify-items: center;
      row-gap: 4px;
      column-gap: 8px;
    }
    .gap-pair { gap: 4px 8px; }
    .flex-short { flex: 1 1 auto; }
    .flex-short2 { flex: 2; }
    .flex-long { flex-grow: 3; flex-shrink: 0; flex-basis: 120px; }
    .disp-block { display: block; }
    .disp-inline { display: inline; }
    .disp-none { display: none; }
    .disp-inline-block { display: inline-block; }
    .disp-grid { display: grid; }
  `,

  typography: `
    .t {
      font-family: "Inter", sans-serif;
      font-size: 1.5rem;
      font-weight: bold;
      font-style: italic;
      line-height: 1.4;
      letter-spacing: 0.05em;
      text-align: center;
      text-transform: uppercase;
      text-decoration: underline;
      white-space: nowrap;
      word-break: break-all;
      overflow-wrap: break-word;
      vertical-align: middle;
      tab-size: 4;
    }
    .t2 {
      font-weight: 600;
      line-height: 24px;
      text-decoration-line: line-through;
      text-decoration-color: #123456;
    }
    .t3 { line-height: 150%; font-size: 12pt; font-weight: normal; }
  `,

  misc: `
    .m {
      opacity: 0.5;
      z-index: 10;
      visibility: hidden;
      pointer-events: none;
      user-select: none;
      cursor: pointer;
      appearance: none;
      object-fit: cover;
      object-position: center;
      overflow: hidden;
    }
    .m2 { overflow-x: auto; overflow-y: scroll; }
    .m3 { overflow: auto hidden; }
    .m4 { z-index: auto; opacity: 1.5; }
    .m5 { cursor: default; position: sticky; }
  `,

  colors: `
    .c1 { color: #abc; }
    .c2 { color: #aabbccdd; }
    .c3 { color: rgb(255, 0, 0); }
    .c4 { color: rgba(0, 0, 255, 0.25); }
    .c5 { color: hsl(120, 100%, 50%); }
    .c6 { color: hsla(120, 100%, 50%, 0.5); }
    .c7 { color: hwb(0 0% 0%); }
    .c8 { color: currentColor; }
    .c9 { background-color: rebeccapurple; }
    .c10 { background-color: transparent; }
  `,

  effects: `
    .grad-linear { background-image: linear-gradient(135deg, #3b82f6 0%, #8b5cf6 100%); }
    .grad-side { background-image: linear-gradient(to right, #f00, #00f); }
    .grad-corner { background-image: linear-gradient(to top left, #f00, #00f); }
    .grad-radial { background-image: radial-gradient(circle at center center, #fff, #000); }
    .grad-turn { background-image: linear-gradient(0.25turn, #fff, #000); }
    .shadow { box-shadow: 0 1px 2px rgba(0,0,0,0.2); }
    .shadow-spread { box-shadow: 1px 2px 3px 4px #000; }
    .shadow-multi { box-shadow: 0 1px 0 #111, 0 2px 0 #222; }
    .shadow-inset { box-shadow: inset 0 0 4px red; }
    .tshadow { text-shadow: 1px 1px 2px #000; }
    .xf { transform: translate(4px, 8px) rotate(45deg) scale(1.5, 2); }
    .xf2 { transform: translateX(1rem) translateY(-2px) scaleX(2) scaleY(0.5); }
    .xf3 { transform: matrix(1, 0, 0, 1, 10, 20); }
    .filt { filter: drop-shadow(0 1px 2px #000); }
    .filt-bad { filter: blur(4px); }
    .bfilt { backdrop-filter: blur(4px); }
  `,

  vars: `
    :root {
      --brand: #3b82f6;
      --brand-dark: #1d4ed8;
      --space: 8px;
      --alias: var(--brand);
      --channels: 255, 0, 0;
      --alpha: 0.5;
      --pair: 4px 8px;
      --cr-runtime-accent: #ff00ff;
    }
    .v1 { color: var(--brand); }
    .v2 { padding: var(--space); }
    .v3 { color: var(--alias); }
    .v4 { color: rgb(var(--channels)); }
    .v5 { color: rgba(var(--channels), var(--alpha)); }
    .v6 { color: var(--missing, #00ff00); }
    .v7 { color: var(--cr-runtime-accent); }
    .v8 { background-color: var(--cr-runtime-accent, #123456); }
    .v9 { box-shadow: 0 1px 2px var(--cr-runtime-accent); }
    .v10 { color: var(--nope); }
  `,

  transitions: `
    .tr1 { transition: color 0.3s ease-in-out 0.1s; }
    .tr2 { transition: all 200ms; }
    .tr3 { transition: color 1s, background-color 2s linear; }
    .tr4 { transition-property: color; transition-duration: 1s; transition-delay: 2s; transition-timing-function: linear; }
    .an1 { animation: spin 2s linear infinite; }
    .an2 { animation: pulse 1s ease 0.5s 3 alternate forwards; }
    .an3 { animation-name: spin; animation-duration: 1s; animation-delay: 1s; animation-iteration-count: 2; animation-direction: reverse; animation-fill-mode: both; animation-play-state: paused; animation-timing-function: ease-in; }
    .tr5 { transition: color var(--dur, 1s); }
  `,

  unparsedLonghands: `
    .ul {
      transition-property: var(--p);
      transition-duration: var(--d);
      transition-delay: var(--dl);
      transition-timing-function: var(--tf);
      animation-name: var(--n);
      animation-duration: var(--ad);
      animation-delay: var(--adl);
      animation-timing-function: var(--atf);
      animation-iteration-count: var(--ic);
      animation-direction: var(--dir);
      animation-fill-mode: var(--fm);
      animation-play-state: var(--ps);
    }
    .ul2 {
      transition: var(--t);
      animation: var(--a);
    }
    .ul3 {
      transform-origin: var(--o);
      backdrop-filter: var(--bf);
    }
  `,

  runtimeEffects: `
    :root {
      --cr-runtime-accent: #ff00ff;
      --cr-runtime-bg: #001122;
      --plain: #445566;
    }
    .re1 { background-image: linear-gradient(90deg, var(--cr-runtime-accent), #000); }
    .re2 { text-shadow: 1px 1px 1px var(--cr-runtime-accent); }
    .re3 { transform: translateX(var(--cr-runtime-x)); }
    .re4 { filter: drop-shadow(0 0 1px var(--cr-runtime-accent)); }
    .re5 { box-shadow: 0 0 0 var(--plain); }
    .re6 { border-color: var(--cr-runtime-accent); }
    .re7 { width: var(--cr-runtime-w); }
  `,

  nestedMedia: `
    @media (min-width: 100px) {
      .n1 { color: #111111; }
      @media (max-width: 900px) {
        .n2 { color: #222222; }
      }
    }
    @media (min-height: 10px) and (max-height: 20px) and (min-width: 30px) {
      .n3 { color: #333333; }
    }
    @media (min-width: 50px) {
      @keyframes inmedia { from { opacity: 0; } to { opacity: 1; } }
    }
  `,

  keyframes: `
    @keyframes spin {
      from { transform: rotate(0deg); }
      to { transform: rotate(360deg); }
    }
    @keyframes fade {
      0% { opacity: 0; }
      50% { opacity: 0.5; background-color: #ff0000; }
      100% { opacity: 1; }
    }
    @keyframes slide {
      from { transform: translateX(0px); opacity: 0; }
      to { transform: translateX(100px); opacity: 1; }
    }
    @keyframes multi {
      0%, 100% { width: 10px; }
      50% { width: 20px; }
    }
    @keyframes scaled {
      from { transform: scale(1); }
      to { transform: scale(2, 3) translate(1px, 2px) matrix(1, 2, 3, 4, 5, 6); }
    }
  `,

  media: `
    .base { color: #000000; }
    @media (min-width: 640px) { .base { color: #111111; } }
    @media (max-width: 480px) { .base { color: #222222; } }
    @media (min-height: 400px) { .base { color: #333333; } }
    @media (max-height: 300px) { .base { color: #444444; } }
    @media screen and (min-width: 1024px) { .base { color: #555555; } }
    @media (min-width: 100px) and (max-width: 200px) { .base { color: #666666; } }
    @media (width >= 700px) { .base { color: #777777; } }
    @media (width <= 900px) { .base { color: #888888; } }
    @media print { .base { color: #999999; } }
    @media (min-width: 20em) { .base { color: #aaaaaa; } }
    @media (orientation: landscape) { .base { color: #bbbbbb; } }
    @media not all and (min-width: 500px) { .base { color: #cccccc; } }
    @media (min-width: 300px) { .base:hover { color: #dddddd; } .nested { color: #eeeeee; } }
  `,

  selectors: `
    .plain { color: #010101; }
    .a:hover { color: #020202; }
    .a:active { color: #030303; }
    .a:focus { color: #040404; }
    .a:visited { color: #050505; }
    .a.b { color: #060606; }
    .p .q { color: #070707; }
    .p > .q { color: #080808; }
    div { color: #090909; }
    #ident { color: #0a0a0a; }
    [data-x] { color: #0b0b0b; }
    * { color: #0c0c0c; }
    .multi1, .multi2 { color: #0d0d0d; }
    .pe::before { color: #0e0e0e; }
  `,

  dropped: `
    .g1 { grid-template-columns: 1fr 1fr; }
    .g2 { grid-area: a; place-items: center; }
    .u1 { float: left; }
    .u2 { content: "x"; }
    .u4 { color: color-mix(in srgb, red, blue); }
    .u5 { background-image: url(a.png); }
    .u6 { transform: skewX(10deg); }
    .u7 { box-shadow: 0 0 0 currentColor; }
    .u8 { background-image: linear-gradient(90deg, #f00 0%, #0f0 25%, #00f 50%, #ff0 75%, #0ff 100%); }
  `,

  customProps: `
    .cp { padding-x: 4px; margin-y: 8px; }
    .cp2 { padding-x: 12; }
    .cp3 { unknown-thing: 5px; }
  `,

  atRules: `
    @font-face { font-family: "X"; src: url(x.woff2); }
    @supports (display: grid) { .s { color: #111111; } }
    .after { color: #222222; }
  `,

  calc: `
    .k1 { width: calc(100% - 10px); }
    .k2 { width: clamp(10px, 5vw, 100px); }
    .k3 { width: min(10px, 5vw); }
    .k4 { width: max(10px, 5vw); }
    .k5 { font-size: clamp(1rem, 2vw, 3rem); }
  `,
};
