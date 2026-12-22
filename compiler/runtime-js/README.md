# @getcreact/creact

The React runtime that runs inside creact's QuickJS engine. It renders `box`, `text`, `image`, `nineslice`, `sprite`, `textinput` and `svg` through `__cr_engine`. See details at [Performance](https://getcreact.com/docs/guides/performance).

```bash
npm install @getcreact/creact react@~19.3.0 react-reconciler@~0.34.0
npm install -D vite-plugin-creact vite
```

The C++ runtime comes from [the creact repository](https://github.com/getcreact/Creact) through CMake. Use the same version of both.

Set `jsxImportSource` in your app's tsconfig. Without it, TypeScript uses React's JSX types, where `text` and `image` are SVG elements.

```jsonc
// tsconfig.json
{
  "compilerOptions": {
    "jsx": "react-jsx",
    "jsxImportSource": "@getcreact/creact"
  }
}
```

Then mount your app:

```tsx
import {createRoot} from "@getcreact/creact";
import App from "./App";

createRoot().render(<App />);
```

Start with [Your first app](https://getcreact.com/docs/start/first-app). Every export is in the [JavaScript API](https://getcreact.com/docs/api/js) reference. The guides cover [the bridge](https://getcreact.com/docs/concepts/bridge), [input](https://getcreact.com/docs/concepts/input), [styling](https://getcreact.com/docs/guides/styling/overview), [web APIs](https://getcreact.com/docs/guides/web-apis-and-intl), [DOM and refs](https://getcreact.com/docs/guides/dom-and-refs) and [testing](https://getcreact.com/docs/guides/testing).

To build and test this package, see [Contributing](https://getcreact.com/docs/project/contributing).

## License

[PolyForm Noncommercial 1.0.0](https://github.com/getcreact/Creact/blob/main/LICENSE). Third-party licenses are in
[THIRD-PARTY-NOTICES.md](https://github.com/getcreact/Creact/blob/main/THIRD-PARTY-NOTICES.md).
