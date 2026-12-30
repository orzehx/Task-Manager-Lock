# Task Manager Lock

A small C++ program for Windows that hides the console window, locks the Task Manager,
and deletes itself when the **ESC** key is pressed.

## Features

- Autostart from the registry (`HKCU\...\Run` — `SystemUpdateService`)
- Task Manager lock (`DisableTaskMgr`)
- Kills `taskmgr.exe` every 100 ms
- Only one instance (mutex `Local\SystemUpdateService`)
- Cleanup after pressing ESC: removes the registry entry, unblocks Task Manager,
  and deletes the `.exe` file via a script in `%TEMP%`

## Compilation

```powershell
g++ -O2 -mwindows Task Manager lock.cpp -o Task Manager lock.exe -ladvapi32 -lshell32
```

Requires MinGW (e.g., WinLibs).

## Usage

1. Run `Task Manager lock.exe`.
2. To remove the program, press **ESC**—it will remove itself.

## Copyright

Copyright (c) 2026 adam223/orzehx/icar0s

All rights reserved. See the [LICENSE](LICENSE) file.

## License

MIT — you may use, copy, modify, and distribute freely,
provided you retain the authorship information.
