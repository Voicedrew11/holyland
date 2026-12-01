#!/usr/bin/env python3
"""Check that a Windows program has every DLL it needs beside it.

    tools/windows_dlls_check.py OBJDUMP PROGRAM.exe

Reads the DLLs PROGRAM imports (with OBJDUMP, llvm-mingw's llvm-objdump), and those that the DLLs beside it import in
turn. Each must be beside the program or be part of Windows. v0.3.0 shipped a kf4.exe that imported
libwinpthread-1.dll without it beside it: Windows refused to start the game (0xC0000135) and only a player saw it.

Part of Windows: an api-ms-win-* or ext-ms-* name, a DLL in the system folder when run on Windows, or a name in
WINDOWS_DLLS below (for a cross build on Linux, where there is no system folder to look in). A new Windows DLL the
program starts to use goes in WINDOWS_DLLS; a DLL from the compiler or a library goes beside the program
(CMakeLists.txt, "put the DLLs the program needs next to it").
"""
import os
import subprocess
import sys

# Windows' own DLLs the game and its DLLs (SDL3, libc++, libunwind, libwinpthread) use, in lower case
WINDOWS_DLLS = {
    "advapi32.dll", "bcrypt.dll", "cfgmgr32.dll", "comdlg32.dll", "crypt32.dll", "d3d11.dll", "d3d12.dll",
    "dbghelp.dll", "dinput8.dll", "dwmapi.dll", "dxgi.dll", "gdi32.dll", "hid.dll", "imm32.dll", "kernel32.dll",
    "msvcrt.dll", "ntdll.dll", "ole32.dll", "oleaut32.dll", "pdh.dll", "powrprof.dll", "setupapi.dll", "shell32.dll",
    "shlwapi.dll", "ucrtbase.dll", "user32.dll", "uxtheme.dll", "version.dll", "winhttp.dll", "winmm.dll",
    "ws2_32.dll", "xinput1_4.dll",
}


def imports(objdump: str, path: str) -> list[str]:
    out = subprocess.run([objdump, "-p", path], check=True, capture_output=True, text=True).stdout
    return [line.split(":", 1)[1].strip() for line in out.splitlines() if line.strip().startswith("DLL Name:")]


def is_windows_dll(name: str, system_dir: str | None) -> bool:
    lower = name.lower()
    if lower.startswith(("api-ms-win-", "ext-ms-")) or lower in WINDOWS_DLLS:
        return True
    return system_dir is not None and os.path.isfile(os.path.join(system_dir, name))


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__.strip().splitlines()[2].strip(), file=sys.stderr)
        return 2
    objdump, program = sys.argv[1], sys.argv[2]
    folder = os.path.dirname(os.path.abspath(program))
    beside = {name.lower(): name for name in os.listdir(folder)}
    system_dir = None
    if os.name == "nt":
        system_dir = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32")

    missing = []  # (DLL, who imports it)
    seen = set()
    todo = [os.path.basename(program)]
    while todo:
        file = todo.pop()
        for dll in imports(objdump, os.path.join(folder, beside.get(file.lower(), file))):
            key = dll.lower()
            if key in seen:
                continue
            seen.add(key)
            if key in beside:
                todo.append(beside[key])
            elif not is_windows_dll(dll, system_dir):
                missing.append((dll, file))

    if missing:
        for dll, file in missing:
            print(f"{dll}: imported by {file}, not beside {os.path.basename(program)} and not part of Windows")
        print("Copy it beside the program (CMakeLists.txt, KF4_RUNTIME_DLLS), or, if it is Windows' own, add it to "
              "WINDOWS_DLLS in tools/windows_dlls_check.py")
        return 1
    print(f"{os.path.basename(program)}: all {len(seen)} DLLs it and its DLLs import are beside it or part of Windows")
    return 0


if __name__ == "__main__":
    sys.exit(main())
