## Build from source

Use Visual Studio 2022 with the desktop C++ workload, CMake 3.24 or newer and Git. From this folder run

    git clone https://github.com/kiVts/swml .sdk
    git -C .sdk checkout d8882da03336dcd10bdca2c4d42bade8a8659f81
    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Run build\Release\check_mod.exe with the path to stormworks64.exe to also check the graphics layout offline. Package build\Release\borderlessworks.dll with mod.ini, settings.default.ini, README.md and LICENSE inside a borderlessworks folder.

## In-game checks

Confirm all three choices appear, cancel a pending change, then apply Borderless. Check Alt+Tab, reopening Graphics, restarting, switching back to Windowed and entering Fullscreen. If the mod fails to load, check the SWML mod log for borderlessworks.
