# ByteLens

ByteLens is a Windows desktop editor for binary files. Each row shows a
byte's hexadecimal offset and its HEX, BIN and CHAR values. Editing any
of the three values updates the other two.

## Build and test

Use C++17, Qt 6 Widgets and Qt Test, a matching 64-bit MinGW compiler,
CMake 3.21 or newer, and Ninja. Follow [BUILD_AND_TEST.txt](BUILD_AND_TEST.txt)
to set up PowerShell and define `$qt`. From the project root, run the
following commands in that session.

```powershell
cmake -S . -B build -G Ninja "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
.\build\ByteLens.exe
```

## Usage

Choose a file at startup, press **Ctrl+O**, or pass a path on the command
line. For example, run `.\build\ByteLens.exe ".\samples\sample bytes.bin"`
from the extracted ZIP.

Double-click a value or press **F2**. Press **Enter** to apply the edit or
**Esc** to cancel. Offsets are read-only. Invalid input leaves the byte unchanged.

| Column | Accepted input | Example |
| --- | --- | --- |
| HEX | Two hexadecimal digits | `41` |
| BIN | Eight binary digits | `01000001` |
| CHAR | One printable ASCII character or a `\xHH` escape | `A` or `\x41` |

**Ctrl+S** saves the current file. **Ctrl+Shift+S** saves a copy and makes
it the active file. ByteLens prompts before closing or switching files
with unsaved changes.

## Known limitations

- Edits replace bytes only. There is no insertion, deletion or undo.
- ByteLens loads the whole file into memory. Large files can make the
  window unresponsive. Files over 2,147,483,647 bytes are rejected.
- ByteLens does not detect changes made by other programs. Restoring a
  byte manually leaves the file marked modified until you save or reload.



