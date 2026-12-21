<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/creact-logo-dark.svg">
    <img alt="creact" src="assets/creact-logo.svg" width="460">
  </picture>
</p>

creact renders a React app natively, with no browser engine. A C++ runtime inside your own executable runs the app in QuickJS-NG, lays it out with Yoga and draws it with SDL3 GPU or OpenGL. You own the window and the run loop; creact draws into them.

## Quickstart

```bash
bun install
bun run doctor
bun run setup
ctest --preset desktop
```

`doctor` checks the toolchain, `setup` builds creact and `ctest` runs the tests. To build an app with creact, follow the [quickstart](https://getcreact.com/docs/start/quickstart). Everything else is in the [docs](https://getcreact.com/docs).

## License

creact is source-available under the [PolyForm Noncommercial License 1.0.0](LICENSE). Noncommercial use is free. Commercial use needs a separate license: contact `ogathedev@gmail.com`. Third-party components keep their own licenses, listed in [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md). Report security issues as described in [`SECURITY.md`](SECURITY.md).
