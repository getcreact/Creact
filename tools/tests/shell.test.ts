import {describe, expect, test} from "bun:test";
import {detectShell, setEnvCommand} from "../system/shell.js";

describe("setEnvCommand", () => {
  test("prints each shell's own syntax", () => {
    expect(setEnvCommand("CREACT_BUILD_DIR", "/b", "posix")).toBe('export CREACT_BUILD_DIR="/b"');
    expect(setEnvCommand("CREACT_BUILD_DIR", "C:\\b", "powershell")).toBe('$env:CREACT_BUILD_DIR = "C:\\b"');
    expect(setEnvCommand("CREACT_BUILD_DIR", "C:\\b", "cmd")).toBe("set CREACT_BUILD_DIR=C:\\b");
  });
});

describe("detectShell", () => {
  const machineModules = ["C:\\Program Files\\WindowsPowerShell\\Modules", "C:\\WINDOWS\\system32\\WindowsPowerShell\\v1.0\\Modules"];
  const userModules = "C:\\Users\\me\\Documents\\WindowsPowerShell\\Modules";

  test("anything that is not Windows is posix", () => {
    expect(detectShell({}, false)).toBe("posix");
  });

  test("Git Bash and MSYS2 on Windows are posix", () => {
    expect(detectShell({SHELL: "/usr/bin/bash"}, true)).toBe("posix");
    expect(detectShell({MSYSTEM: "MINGW64"}, true)).toBe("posix");
  });

  test("PowerShell adds the per-user module path, cmd only has the machine ones", () => {
    expect(detectShell({PSModulePath: machineModules.join(";")}, true)).toBe("cmd");
    expect(detectShell({PSModulePath: [userModules, ...machineModules].join(";")}, true)).toBe("powershell");
  });
});
