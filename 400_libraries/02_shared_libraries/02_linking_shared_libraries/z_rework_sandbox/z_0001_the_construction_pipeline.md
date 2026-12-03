# The Linux Shared Library Construction Pipeline
We've already established how to construct a static library. Let's compare that process with the construction of a shared library.
```mermaid
flowchart TD
    A["Source files (.cpp)"]
    A -->|"g++ -c"| B["Object files (.o)"]
    A -->|"g++ -c -fPIC"| C["Position-independent object files (.o)"]
    B -->|"ar rcs"| D["Static library (.a)"]
    C -->|"g++ -shared"| E["Shared library (.so)"]
```
Notice the fundamental difference:
|Static library|	Shared library
|:-|:-|
|Constructed using an archiver|	Constructed using a linker|
|Archive containing object files|	ELF shared object on Linux|
|Members remain separate|	Input sections are linked together|
|Required code incorporated into the executable|	Code remains in a separate library|
|Original library not required at runtime|	Library generally required at runtime|  
```Bash
z_01_constructing_shared_libraries$
├── build
└── src
    ├── add.cpp
    ├── main.cpp
    ├── multiply.cpp
    ├── numbers.h
    └── subtract.cpp
```
### Our immediate objective
```mermaid

flowchart TD
    subgraph Source["Source files"]
        A["add.cpp"]
        B["subtract.cpp"]
        C["multiply.cpp"]
    end

    subgraph Objects["Object files"]
        AO["add.o"]
        BO["subtract.o"]
        CO["multiply.o"]
    end

    A -->|"g++ -fPIC -c"| AO
    B -->|"g++ -fPIC -c"| BO
    C -->|"g++ -fPIC -c"| CO

    AO --> L["Linker"]
    BO --> L
    CO --> L

    L -->|"g++ -shared"| SO["libnumbers.so"]
```
#### Constructing the shared library from object files

Construct our object files:
```Bash
g++ -fPIC -c src/add.cpp      -o build/add.o
g++ -fPIC -c src/subtract.cpp -o build/subtract.o
g++ -fPIC -c src/multiply.cpp -o build/multiply.o
```

Then construct our shared library:
```Bash
g++ -shared build/add.o \
            build/subtract.o \
            build/multiply.o \
            -o build/libnumbers.so
```

And finally, inspect it:
```Bash
file build/add.o
file build/libnumbers.so
nm -C build/libnumbers.so
```
**`file build/add.o` output:**
```Bash
$ file build/add.o build/add.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped  
```
**`file build/libnumbers.so` output:**
```Bash
$ file build/libnumbers.so
build/libnumbers.so: ELF 64-bit LSB shared object, x86-64, version 1 (SYSV), dynamically linked, BuildID[sha1]=41b057ac848cadcfe2f422f508336088d9cae72a, not stripped  
```
**`nm -C build/libnumbers.so` output:**
```Bash
0000000000003e90 d _DYNAMIC
0000000000004000 d _GLOBAL_OFFSET_TABLE_
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
0000000000001127 T multiply(int, int)
0000000000001111 T subtract(int, int)
00000000000020f0 r __FRAME_END__
0000000000002000 r __GNU_EH_FRAME_HDR
0000000000004020 d __TMC_END__
                 w __cxa_finalize
00000000000010b0 t __do_global_dtors_aux
0000000000003e88 d __do_global_dtors_aux_fini_array_entry
0000000000004018 d __dso_handle
0000000000003e80 d __frame_dummy_init_array_entry
                 w __gmon_start__
0000000000001140 t _fini
0000000000001000 t _init
0000000000004020 b completed.0
0000000000001040 t deregister_tm_clones
00000000000010f0 t frame_dummy
0000000000001070 t register_tm_clones
```
> **Note:** the table directly above is referred to as the ELF file's **symbol table**(this particular one in `-C`, human-readable format)
---
### Two types of ELF symbol tables
|Section|	Name|	Purpose|
|:-|:-|:-|
|`.symtab`|	Symbol table|	General symbol information, including local and global symbols.|
|`.dynsym`|	Dynamic symbol table|	Symbol information needed for dynamic linking.|  

### Commands for inspecting symbol tables
|Command|	Description|
|:-|:-|
|`nm -C build/libnumbers.so`|	Display the ordinary symbol table.|
|`nm -DC build/libnumbers.so`|	Display the dynamic symbol table.|
|`readelf -sW build/libnumbers.so`|	Display detailed symbol table entries.|
|`readelf --dyn-syms -W build/libnumbers.so`|	Display detailed dynamic symbol table entries.|
|`readelf -sW build/libnumbers.so`|	Display more detailed symbol table entries.|
[see examples](z_0002_symtab_cmds.md)
---