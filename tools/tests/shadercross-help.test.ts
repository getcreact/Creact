import {describe, expect, test} from "bun:test";
import {shadercrossInstallHelp} from "../shaders/shadercross.js";

const MACOS_HELP = [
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
  "",
  "Then put it on PATH, or point creact straight at it:",
  '  export CREACT_SHADERCROSS_EXE="/path/to/shadercross"',
  "  (or configure with -DCREACT_SHADERCROSS_EXE=/path/to/shadercross)",
];

const LINUX_HELP = [
  "Linux: no apt/dnf/flatpak package exists.",
  "",
  "  nix-shell -p sdl3-shadercross     # nixos-unstable only, not 25.05/25.11",
  "  yay -S sdl3_shadercross-git       # Arch (AUR, x86_64)",
  "",
  "vcpkg (Windows x86/x64/arm64 and Linux x64 only, because the directx-dxc dependency",
  "has no macOS or arm64-linux port):",
  "  git clone https://github.com/microsoft/vcpkg ~/vcpkg",
  "  ~/vcpkg/bootstrap-vcpkg.sh            # bootstrap-vcpkg.bat on Windows",
  "  ~/vcpkg/vcpkg install sdl3-shadercross",
  "  export VCPKG_ROOT=~/vcpkg             # creact then finds it automatically",
  "  installs <vcpkg>/installed/<triplet>/tools/sdl3-shadercross/shadercross",
  "",
  "Build from source against system SDL3/spirv-cross (fast, Windows and Linux x64):",
  "  git clone https://github.com/libsdl-org/SDL_shadercross",
  "  cd SDL_shadercross",
  "  cmake -P build-scripts/download-prebuilt-DirectXShaderCompiler.cmake",
  "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=OFF \\",
  "        -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON",
  "  cmake --build build --config Release --parallel",
  "  cmake --install build --config Release",
  "",
  "Then put it on PATH, or point creact straight at it:",
  '  export CREACT_SHADERCROSS_EXE="/path/to/shadercross"',
  "  (or configure with -DCREACT_SHADERCROSS_EXE=/path/to/shadercross)",
];

const WINDOWS_POWERSHELL_HELP = [
  "Windows: there are no official prebuilt binaries. Upstream publishes no",
  "GitHub releases, only expiring CI artifacts. Use vcpkg or build from source.",
  "",
  "vcpkg (Windows x86/x64/arm64 and Linux x64 only, because the directx-dxc dependency",
  "has no macOS or arm64-linux port):",
  "  git clone https://github.com/microsoft/vcpkg C:\\vcpkg",
  "  C:\\vcpkg\\bootstrap-vcpkg.bat",
  "  C:\\vcpkg\\vcpkg.exe install sdl3-shadercross",
  "It lands in <vcpkg>\\installed\\<triplet>\\tools\\sdl3-shadercross\\shadercross.exe.",
  "creact finds it through VCPKG_ROOT. Set it for this shell and for future ones:",
  '  $env:VCPKG_ROOT = "C:\\vcpkg"',
  "  setx VCPKG_ROOT C:\\vcpkg",
  "",
  "Build from source against system SDL3/spirv-cross (fast, Windows and Linux x64):",
  "  git clone https://github.com/libsdl-org/SDL_shadercross",
  "  cd SDL_shadercross",
  "  cmake -P build-scripts/download-prebuilt-DirectXShaderCompiler.cmake",
  "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=OFF -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON",
  "  cmake --build build --config Release --parallel",
  "  cmake --install build --config Release",
  "",
  "Then put it on PATH, or point creact straight at it:",
  '  $env:CREACT_SHADERCROSS_EXE = "C:\\path\\to\\shadercross.exe"',
  "  (or configure with -DCREACT_SHADERCROSS_EXE=C:/path/to/shadercross.exe)",
];

const OTHER_PLATFORM_HELP = [
  "Windows: there are no official prebuilt binaries. Upstream publishes no",
  "GitHub releases, only expiring CI artifacts. Use vcpkg or build from source.",
  "",
  "vcpkg (Windows x86/x64/arm64 and Linux x64 only, because the directx-dxc dependency",
  "has no macOS or arm64-linux port):",
  "  git clone https://github.com/microsoft/vcpkg ~/vcpkg",
  "  ~/vcpkg/bootstrap-vcpkg.sh            # bootstrap-vcpkg.bat on Windows",
  "  ~/vcpkg/vcpkg install sdl3-shadercross",
  "  export VCPKG_ROOT=~/vcpkg             # creact then finds it automatically",
  "  installs <vcpkg>/installed/<triplet>/tools/sdl3-shadercross/shadercross",
  "",
  "Build from source against system SDL3/spirv-cross (fast, Windows and Linux x64):",
  "  git clone https://github.com/libsdl-org/SDL_shadercross",
  "  cd SDL_shadercross",
  "  cmake -P build-scripts/download-prebuilt-DirectXShaderCompiler.cmake",
  "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSDLSHADERCROSS_VENDORED=OFF \\",
  "        -DSDLSHADERCROSS_CLI=ON -DSDLSHADERCROSS_INSTALL=ON",
  "  cmake --build build --config Release --parallel",
  "  cmake --install build --config Release",
  "",
  "Then put it on PATH, or point creact straight at it:",
  '  export CREACT_SHADERCROSS_EXE="/path/to/shadercross"',
  "  (or configure with -DCREACT_SHADERCROSS_EXE=/path/to/shadercross)",
];

describe("shadercrossInstallHelp", () => {
  test("macOS points at the glslc fallback and the vendored source build", () => {
    expect(shadercrossInstallHelp("darwin", "posix")).toEqual(MACOS_HELP);
  });

  test("Linux lists the community packages, vcpkg and the prebuilt DXC source build", () => {
    expect(shadercrossInstallHelp("linux", "posix")).toEqual(LINUX_HELP);
  });

  test("Windows prints Windows paths in the shell's own syntax", () => {
    expect(shadercrossInstallHelp("win32", "powershell")).toEqual(WINDOWS_POWERSHELL_HELP);
  });

  test("Windows in cmd differs only in how variables are set", () => {
    const expected = WINDOWS_POWERSHELL_HELP.map((line) =>
      line
        .replace('$env:VCPKG_ROOT = "C:\\vcpkg"', "set VCPKG_ROOT=C:\\vcpkg")
        .replace('$env:CREACT_SHADERCROSS_EXE = "C:\\path\\to\\shadercross.exe"', "set CREACT_SHADERCROSS_EXE=C:\\path\\to\\shadercross.exe"),
    );
    expect(shadercrossInstallHelp("win32", "cmd")).toEqual(expected);
  });

  test("any other platform gets the Windows text with posix paths", () => {
    expect(shadercrossInstallHelp("freebsd", "posix")).toEqual(OTHER_PLATFORM_HELP);
  });
});
