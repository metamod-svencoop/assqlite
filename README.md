# assqlite

Independent `assqlite` (AngelScript SQLite3) component of [metamod-svencoop](https://github.com/metamod-svencoop/metamod-svencoop).

SQLite3 (amalgamation, Public Domain) is compiled from source and statically linked into `assqlite.dll` / `assqlite.so`, so Windows x86/x64 and Linux i386/x86_64 all work out of the box without any external `sqlite3.dll` or `libsqlite3.so` runtime dependency.

Usage is documented in [USAGE.md](USAGE.md).

## Build

CMake 3.21+, Git, and Windows MSVC (Win32 / x64) or Linux GCC (i386 multilib / x86_64) are required.

```sh
git clone --recursive https://github.com/metamod-svencoop/assqlite.git
cd assqlite

# Windows x86
cmake -S . -B build/x86/Release -A Win32
cmake --build build/x86/Release --config Release --parallel 4
ctest --test-dir build/x86/Release -C Release --output-on-failure
cmake --install build/x86/Release --config Release

# Windows x64
cmake -S . -B build/x64/Release -A x64
cmake --build build/x64/Release --config Release --parallel 4
ctest --test-dir build/x64/Release -C Release --output-on-failure
cmake --install build/x64/Release --config Release
```

On Linux:

```sh
# Linux x86 (requires gcc-multilib g++-multilib)
cmake -S . -B build/x86/Release -DCMAKE_BUILD_TYPE=Release
cmake --build build/x86/Release --parallel 4
ctest --test-dir build/x86/Release --output-on-failure
cmake --install build/x86/Release

# Linux x64
cmake -S . -B build/x64/Release -DCMAKE_BUILD_TYPE=Release -DMETAMOD_64BIT=ON
cmake --build build/x64/Release --parallel 4
ctest --test-dir build/x64/Release --output-on-failure
cmake --install build/x64/Release
```

Dependency override variables (`METAMOD_SOURCE_PATH`, `ASEXT_SOURCE_PATH`, `ANGELSCRIPT_SOURCE_PATH`, `SQLITE3_SOURCE_PATH`, `FORMAT_VALIDATION_SOURCE_PATH`) can point to local clones or directories; when empty, pinned revisions/archives are fetched automatically via CMake `FetchContent`.

## Formatting

```sh
python -m pip install clang-format==23.1.3
cmake -S . -B build/format -DFORMAT_VALIDATION_ONLY=ON
cmake --build build/format --target format-check
cmake --build build/format --target format
```

See [USAGE.md](USAGE.md) for AngelScript APIs and examples.
