# vite-plugin-creact

This Vite plugin builds a React app for the [creact](https://github.com/getcreact/Creact) runtime. It compiles your app into one `app.bundle.js` and your CSS into the JSON style tables the runtime loads.

## Install

Not on npm yet. Build it in the creact checkout, then link it into your app:

```bash
bun install && bun run build:tooling
cd compiler/runtime-js && bun link && cd ../vite-plugin-creact && bun link
# in the app
bun link creact --save && bun link vite-plugin-creact --save
```

npm, pnpm and tarball installs are in [JS toolchain](https://getcreact.com/docs/integration/js-toolchain#install-into-the-app).

## Use

```ts
// vite.config.ts
import {defineConfig} from "vite";
import creact from "vite-plugin-creact";

export default defineConfig({
  plugins: [creact()],
  build: {rollupOptions: {input: "src/main.tsx"}, emptyOutDir: false},
});
```

The app's `tsconfig.json` needs `"jsxImportSource": "creact"`.

## Docs

- [Configuration, options and build output](https://getcreact.com/docs/integration/js-toolchain)
- [Every option](https://getcreact.com/docs/api/vite-plugin)
- [Styling](https://getcreact.com/docs/guides/styling/overview), including Tailwind and build findings
- [How CSS is compiled](https://getcreact.com/docs/concepts/styles)
- [How HTML tags map to creact elements](https://getcreact.com/docs/reference/elements#how-a-tag-becomes-a-primitive)
- [Known limits](https://getcreact.com/docs/project/known-limits)
- [Troubleshooting](https://getcreact.com/docs/guides/debugging#styles-do-not-apply)
