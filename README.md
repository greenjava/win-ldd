# ldd for Windows

[![CI](https://github.com/greenjava/win-ldd/actions/workflows/ci.yml/badge.svg)](https://github.com/greenjava/win-ldd/actions/workflows/ci.yml)

A small `ldd` for Windows: given a PE file, list the DLLs it imports and where Windows would load them from.

```
> ldd.exe C:\Windows\System32\version.dll
C:\Windows\System32\version.dll
	ADVAPI32.dll => C:\WINDOWS\System32\ADVAPI32.dll
	KERNEL32.dll => C:\WINDOWS\System32\KERNEL32.dll
	VCRUNTIME140.dll =>
	...
```

An empty path after `=>` means the loader could not find that DLL.

## How it works

The file is mapped with `LoadLibraryEx(..., DONT_RESOLVE_DLL_REFERENCES)`: the image is loaded, but no import is resolved and no `DllMain` runs.
The import directory is then read straight from the mapped image.
Nothing from the analysed binary is executed.

## Usage

```
ldd FILE...
```

- Imports are listed alphabetically, one per line, as `NAME => PATH`.
- The resolved path is what the *current* process's DLL search order would find; it is not necessarily the DLL sitting next to the analysed file (see Limitations).
- A file that cannot be loaded prints a message on stderr and sets a failing exit status.
- Exit status: `0` if every file was loaded, `1` otherwise.

## Download

Prebuilt binaries are attached to the [releases](https://github.com/greenjava/win-ldd/releases), as `ldd-<version>-x64.zip` and `ldd-<version>-x86.zip`.
Pick the one matching the files you want to inspect.

## Requirements

- Windows Vista or later.
- A C++11 compiler (MSVC 2015+ or MinGW-w64) and CMake 3.16+.

## Build

With the default generator (Visual Studio, multi-configuration):

```
cmake -S . -B build
cmake --build build --config Release
```

With Ninja or Makefiles (single-configuration):

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The binary is `build\Release\ldd.exe` or `build\ldd.exe`, depending on the generator.
Install with:

```
cmake --install build --prefix <dir>
```

## Limitations

- **Same architecture only.** `LoadLibraryEx` cannot load a module built for another architecture: a 32-bit `ldd.exe` cannot inspect 64-bit DLLs, and the other way around.
  Build the matching version.
  This is also what makes the PE headers safe to read straight from the mapped image.
- **Paths follow the analysing process, not the analysed file.** Only the standard search order applies (the directory of `ldd.exe`, `System32`, `PATH`, ...).
  Sibling DLLs of the target are not searched, hence the empty paths in some cases.
- **Direct imports only**, no transitive closure: run it again on each dependency to walk the tree.
- **Delay-loaded imports** (`delayimp`) are not listed.
- **API sets** (`api-ms-win-*.dll`) may resolve to an empty path.

## License

MIT, see [LICENSE](LICENSE).
