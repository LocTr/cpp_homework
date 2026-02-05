# SCIP Setup Guide for MinGW on Windows

This guide explains how to use SCIP optimization library with MinGW/g++ compiler on Windows.

## Prerequisites

1. **MinGW/MSYS2 with g++**
   - Download and install MSYS2 from https://www.msys2.org/
   - Install g++ compiler:
     ```bash
     pacman -S mingw-w64-x86_64-gcc
     ```
   - Add to PATH: `C:\msys64\mingw64\bin`

2. **CMake**
   - Install via winget:
     ```powershell
     winget install Kitware.CMake
     ```
   - Or download installer from https://cmake.org/download/

3. **Visual C++ Redistributable**
   - Download and install from https://aka.ms/vs/17/release/vc_redist.x64.exe
   - Required to run SCIP's MSVC-compiled DLLs

4. **Git** (optional, for cloning repositories)
   ```powershell
   winget install Git.Git
   ```

## SCIP Installation

### Step 1: Download SCIP

Download the pre-built SCIP binaries from https://www.scipopt.org/

Extract to `C:\scip` (or your preferred location). Your folder structure should be:
```
C:\scip\
  ├── bin\      (DLL files)
  ├── include\  (header files)
  └── lib\      (MSVC library files)
```

### Step 2: Create MinGW-Compatible Import Libraries

SCIP's pre-built binaries use MSVC format, but we can create MinGW-compatible import libraries:

```powershell
# Navigate to SCIP bin directory
cd C:\scip\bin

# Generate definition file from DLL
gendef libscip.dll

# Create MinGW import library
dlltool -d libscip.def -D libscip.dll -l libscip.a

# Copy import library to lib folder
copy libscip.a C:\scip\lib\
```

**Note**: `gendef` and `dlltool` come with MinGW/MSYS2.

### Step 3: Copy DLLs to Your Project

Copy all DLL files from `C:\scip\bin\` to your project directory:

```powershell
copy "C:\scip\bin\*.dll" "C:\path\to\your\project\"
```

Or add `C:\scip\bin` to your system PATH.

## VS Code Configuration

### Configure IntelliSense

Create or update `.vscode/c_cpp_properties.json` in your workspace:

```json
{
    "configurations": [
        {
            "name": "Win32",
            "includePath": [
                "${workspaceFolder}/**",
                "C:/scip/include"
            ],
            "defines": [
                "_DEBUG",
                "UNICODE",
                "_UNICODE"
            ],
            "compilerPath": "C:/msys64/mingw64/bin/g++.exe",
            "cStandard": "c17",
            "cppStandard": "c++17",
            "intelliSenseMode": "windows-gcc-x64"
        }
    ],
    "version": 4
}
```

**Note**: Adjust `compilerPath` to match your g++ location. Find it with:
```powershell
where.exe g++
```

### Reload VS Code

After creating/updating the configuration:
- Press `Ctrl+Shift+P`
- Type "Developer: Reload Window"
- Press Enter

## Using SCIP in Your Code

### Include Headers

```cpp
#include <scip/scip.h>
#include <scip/scipdefplugins.h>
```

### Compile Command

```powershell
g++ -std=c++17 your_file.cpp -IC:\scip\include -LC:\scip\lib -lscip -o output.exe
```

**With multiple files:**
```powershell
g++ -std=c++17 main.cpp graph.cpp node.cpp arc.cpp pugixml.cpp `
    -IC:\scip\include -LC:\scip\lib -lscip -o main.exe
```

### Compilation Flags Explained

- `-std=c++17` : Use C++17 standard
- `-IC:\scip\include` : Add SCIP include directory
- `-LC:\scip\lib` : Add SCIP library directory
- `-lscip` : Link against SCIP library
- `-o output.exe` : Output executable name

## Test Your Setup

Create a test file `test_scip.cpp`:

```cpp
#include <scip/scip.h>
#include <scip/scipdefplugins.h>
#include <iostream>

int main() {
    SCIP* scip = NULL;
    
    // Create SCIP instance
    SCIP_CALL_ABORT(SCIPcreate(&scip));
    
    // Include default plugins
    SCIP_CALL_ABORT(SCIPincludeDefaultPlugins(scip));
    
    std::cout << "SCIP initialized successfully!" << std::endl;
    std::cout << "SCIP version: " << SCIPversion() << std::endl;
    
    // Free SCIP
    SCIP_CALL_ABORT(SCIPfree(&scip));
    
    return 0;
}
```

Compile and run:
```powershell
g++ -std=c++17 test_scip.cpp -IC:\scip\include -LC:\scip\lib -lscip -o test_scip
.\test_scip.exe
```

Expected output:
```
SCIP initialized successfully!
SCIP version: 10
```

## Troubleshooting

### Issue: "cannot open file libscip.lib"

**Solution**: Make sure you created the MinGW import library (`libscip.a`) in Step 2.

### Issue: DLL not found when running

**Solution**: Copy DLL files to your project directory or add `C:\scip\bin` to PATH:
```powershell
$env:PATH += ";C:\scip\bin"
```

### Issue: IntelliSense errors in VS Code

**Solution**: 
1. Check `c_cpp_properties.json` has correct paths
2. Reload VS Code window
3. Verify compiler path with `where.exe g++`

### Issue: "gendef: command not found"

**Solution**: Install binutils in MSYS2:
```bash
pacman -S mingw-w64-x86_64-binutils
```

### Issue: Linking errors with undefined references

**Solution**: You may need additional SCIP dependency libraries:
```powershell
g++ ... -lscip -lsoplex -lpapilo-core -o output.exe
```

## Additional Notes

- SCIP pre-built binaries are compiled with MSVC, but work with MinGW through import libraries
- The Visual C++ Redistributable provides runtime DLLs needed for SCIP
- For best performance, consider building SCIP from source with MinGW (takes 30-60 minutes)
- This setup has been tested with SCIP 9.x and 10.x

## References

- SCIP Website: https://www.scipopt.org/
- SCIP Documentation: https://www.scipopt.org/doc/html/
- MSYS2 Website: https://www.msys2.org/
- CMake Website: https://cmake.org/
