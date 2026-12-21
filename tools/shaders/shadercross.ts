import {existsSync} from "node:fs";
import {join} from "node:path";
import {buildDirCandidates, existingCachePath} from "../cmake/cache.js";
import {exeName, existingEnvPath, onPath, repoRoot} from "../system/process.js";
import {detectShell, type Shell, setEnvCommand} from "../system/shell.js";

const VCPKG_TRIPLETS = ["x64-windows", "x86-windows", "arm64-windows", "x64-linux", "arm64-linux", "arm64-osx", "x64-osx"];

const SHADERCROSS_EXE_NAME = exeName("shadercross");

function fromVcpkgTree(env: NodeJS.ProcessEnv): string | null {
  const roots: string[] = [];
  if (env.VCPKG_INSTALLED_DIR) roots.push(env.VCPKG_INSTALLED_DIR);

  roots.push(join(repoRoot, "vcpkg_installed"));
  for (const dir of buildDirCandidates(env)) roots.push(join(dir, "vcpkg_installed"));
  if (env.VCPKG_ROOT) roots.push(join(env.VCPKG_ROOT, "installed"));

  for (const root of roots) {
    for (const triplet of VCPKG_TRIPLETS) {
      const candidate = join(root, triplet, "tools", "sdl3-shadercross", SHADERCROSS_EXE_NAME);
      if (existsSync(candidate)) return candidate;
    }
  }

  return null;
}

export function findShadercross(env: NodeJS.ProcessEnv): string | null {
  return existingEnvPath("CREACT_SHADERCROSS_EXE", env) ?? onPath("shadercross", env) ?? existingCachePath("CREACT_SHADERCROSS_EXE", env) ?? fromVcpkgTree(env);
}

const VCPKG_INTRO_LINES = ["vcpkg (Windows x86/x64/arm64 and Linux x64 only, because the directx-dxc dependency", "has no macOS or arm64-linux port):"];

const VCPKG_POSIX_LINES = [
  ...VCPKG_INTRO_LINES,
  "  git clone https://github.com/microsoft/vcpkg ~/vcpkg",
  "  ~/vcpkg/bootstrap-vcpkg.sh            # bootstrap-vcpkg.bat on Windows",
  "  ~/vcpkg/vcpkg install sdl3-shadercross",
  "  export VCPKG_ROOT=~/vcpkg             # creact then finds it automatically",
  "  installs <vcpkg>/installed/<triplet>/tools/sdl3-shadercross/shadercross",
];

function vcpkgWindowsLines(shell: Shell): string[] {
  return [
    ...VCPKG_INTRO_LINES,
    "  git clone https://github.com/microsoft/vcpkg C:\\vcpkg",
    "  C:\\vcpkg\\bootstrap-vcpkg.bat",
    "  C:\\vcpkg\\vcpkg.exe install sdl3-shadercross",
    "It lands in <vcpkg>\\installed\\<triplet>\\tools\\sdl3-shadercross\\shadercross.exe.",
    "creact finds it through VCPKG_ROOT. Set it for this shell and for future ones:",
    `  ${setEnvCommand("VCPKG_ROOT", "C:\\vcpkg", shell)}`,
    "  setx VCPKG_ROOT C:\\vcpkg",
  ];
}

const PREBUILT_DXC_CONFIGURE_POSIX_LINES = [
  "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=OFF \\",
  "        -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON",
];

const PREBUILT_DXC_CONFIGURE_WINDOWS_LINES = ["  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=OFF -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON"];

function sourcePrebuiltDxcLines(windows: boolean): string[] {
  return [
    "Build from source against system SDL3/spirv-cross (fast, Windows and Linux x64):",
    "  git clone https://github.com/libsdl-org/SDL_shadercross",
    "  cd SDL_shadercross",
    "  cmake -P build-scripts/download-prebuilt-DirectXShaderCompiler.cmake",
    ...(windows ? PREBUILT_DXC_CONFIGURE_WINDOWS_LINES : PREBUILT_DXC_CONFIGURE_POSIX_LINES),
    "  cmake --build build --config Release --parallel",
    "  cmake --install build --config Release",
  ];
}

const SOURCE_VENDORED_LINES = [
  "Build from source, vendored (slow because it builds DXC/LLVM in-tree, but it is the",
  "only route on macOS, since no prebuilt DXC exists there):",
  "  git clone --recursive https://github.com/libsdl-org/SDL_shadercross",
  "  cd SDL_shadercross",
  "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=ON \\",
  "        -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON \\",
  '        -DCMAKE_INSTALL_PREFIX="$PWD/prefix"',
  "  cmake --build build --config Release --parallel",
  "  cmake --install build --config Release",
  "  -> $PWD/prefix/bin/shadercross",
];

function macosHelp(): string[] {
  return [
    "macOS: skip shadercross, the glslc + spirv-cross fallback covers Metal:",
    "",
    "  brew install shaderc spirv-cross",
    "",
    "shadercross itself has no Homebrew formula and no vcpkg port that works here,",
    "so it has to be built from source:",
    "",
    "  brew install bison cpanm && cpanm install JSON   # vkd3d needs these for DXBC",
    '  export PATH="$(brew --prefix bison)/bin:$PATH"',
    "",
    ...SOURCE_VENDORED_LINES,
  ];
}

function linuxHelp(): string[] {
  return [
    "Linux: no apt/dnf/flatpak package exists.",
    "",
    "  nix-shell -p sdl3-shadercross     # nixos-unstable only, not 25.05/25.11",
    "  yay -S sdl3_shadercross-git       # Arch (AUR, x86_64)",
    "",
    ...VCPKG_POSIX_LINES,
    "",
    ...sourcePrebuiltDxcLines(false),
  ];
}

function windowsHelp(windows: boolean, shell: Shell): string[] {
  return [
    "Windows: there are no official prebuilt binaries. Upstream publishes no",
    "GitHub releases, only expiring CI artifacts. Use vcpkg or build from source.",
    "",
    ...(windows ? vcpkgWindowsLines(shell) : VCPKG_POSIX_LINES),
    "",
    ...sourcePrebuiltDxcLines(windows),
  ];
}

function overrideHelp(windows: boolean, shell: Shell): string[] {
  const exe = exeName("shadercross", windows);
  const nativePath = windows ? `C:\\path\\to\\${exe}` : `/path/to/${exe}`;
  const cmakePath = windows ? `C:/path/to/${exe}` : `/path/to/${exe}`;

  return [
    "",
    "Then put it on PATH, or point creact straight at it:",
    `  ${setEnvCommand("CREACT_SHADERCROSS_EXE", nativePath, shell)}`,
    `  (or configure with -DCREACT_SHADERCROSS_EXE=${cmakePath})`,
  ];
}

function platformHelp(platform: NodeJS.Platform, shell: Shell): string[] {
  if (platform === "darwin") return macosHelp();

  if (platform === "linux") return linuxHelp();

  return windowsHelp(platform === "win32", shell);
}

export function shadercrossInstallHelp(platform: NodeJS.Platform, shell: Shell): string[] {
  return [...platformHelp(platform, shell), ...overrideHelp(platform === "win32", shell)];
}

export function printShadercrossHelp(env: NodeJS.ProcessEnv): void {
  for (const line of shadercrossInstallHelp(process.platform, detectShell(env))) console.error(line);
}
