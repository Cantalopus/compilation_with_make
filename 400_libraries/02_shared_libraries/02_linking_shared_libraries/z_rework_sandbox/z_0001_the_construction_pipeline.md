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
# Linking Our Binary
Now that we've used the linker to build our shared library, we now need to link build/main.o and ../z_01.../build/libnumbers.so. We use:
```Bash
g++ build/main.o \
    -L../01_constructing_shared_libraries/build \
    -lnumbers \
    -o build/main
```
|Option|	Meaning|
|:-|:-|
|`-L/path`|	Add a directory to the linker's library search paths|
|`-lNAME`|	Link against a library named libNAME.so or libNAME.a|
  
### Inspecting our executable
```Bash
readelf -d build/main | grep -E 'NEEDED'
```
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)      Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)      Shared library: [libc.so.6]
 ```
 > important: Unlike our static library, the executable now records a dependency on an external shared library.

We can also inspect its dependencies with:
```Bash
ldd build/main
```
#### **Output:**
```Bash
linux-vdso.so.1 (0x0000*********000)
libnumbers.so => not found
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000*******00000)
/lib64/ld-linux-x86-64.so.2 (0x0000*********000)
```
> Importat: Notice, when **l**isting **d**ynamic-**d**ependancies(with `ldd build/main`), libnumbers.so lists dynamic-dependancies as **not found**

It's important to understand:
- -L tells the linker where to find a library during the build.
- The dynamic loader needs to know where to find that library when the executable runs.

### Running the executable:
```Bash
./build/main
```
#### **Output:**
```Bash
./build/main: error while loading shared libraries: libnumbers.so: cannot open shared object file: No such file or directory
```
> Important: We've successfully compiled and linked our executable, but we cannot run it because the dynamic loader cannot locate libnumbers.so.  
  
This introduces an important distiction between **link-time library searching** and **runtime library searching**.  
  
## Linker vs. dynamic loader
Remember the command we used to construct the executable:
```Bash
g++ build/main.o \
    -L../01_constructing_shared_libraries/build \
    -lnumbers \
    -o build/main
```
The `-L` option allowed the linker to locate `libnumbers.so` during the linking operation. However, `-L` **does not embed that search path into the resulting executable.  
```mermaid

flowchart TD
    subgraph BUILD["Build Time"]
        A["main.o"] --> C["Linker"]
        B["libnumbers.so"] --> C
        L["-L search path"] -.-> C
        C --> D["Executable"]
    end

    subgraph RUNTIME["Runtime"]
        D --> E["Dynamic Loader"]
        E --> F{"Can locate libnumbers.so?"}
        F -->|Yes| G["Execute program"]
        F -->|No| H["Loading error"]
    end

    classDef success fill:#16a34a18,stroke:#16a34a
    classDef failure fill:#dc262618,stroke:#dc2626
    class G success
    class H failure
```  
> Important: Our problem is occuring at runtime, **not** build time.  
  
Before fixing anything, let's examine what the linker actually recorded inside our executable.  
```Bash
readelf -d build/main | grep NEEDED
```
#### **Output:**
```Bash
0x0000000000000001 (NEEDED) Shared library: [libnumbers.so]
0x0000000000000001 (NEEDED) Shared library: [libc.so.6]
```  
Notice that it records the library's name, not its location.  
  
Now we can **list dynamic dependancies** with `ldd`:
```Bash
ldd build/main
```
#### **Output:**
```Bash
linux-vdso.so.1 (0x0000*********000)
libnumbers.so => not found
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000*******00000)
/lib64/ld-linux-x86-64.so.2 (0x0000*********000)
```
## Introducing `LD_LIBRARY_PATH`
`LD_LIBRARY_PATH` is an **environment variable** that allows us to specify additional directories for the dynamic-loader to search.  
  
From our current working directory, we execute:
```Bash
LD_LIBRARY_PATH=../z_01_constructing_shared_libraries/build ./build/main; echo $?
```
#### **Output:**
```Bash
16
```
> Important: Notice that we aren't recompiling or relinking anything. We're using the exact same executable that failed prior.  
>> We're simply providing the dynamic-loader with information that it didn't previously have.  
  
## We try running `./build/main` again:
```Bash
./build/main
```
#### **Output:**
```Bash
./build/main: error while loading shared libraries: libnumbers.so: cannot open shared object file: No such file or directory
```
## Scope of `LD_LIBRARY_PATH`  
When we write:
```Bash
LD_LIBRARY_PATH=some_directory ./build/main
```  
The environment variable is supplied to that particular command. It does not permanently modify our current shell's environment.  
  
### **Experiment A** -- Temporary environment variable  
```Bash
LD_LIBRARY_PATH=../z_01_constructing_shared_libraries/build ./build/main

echo "$LD_LIBRARY_PATH"
```
#### **Output:**
```Bash
   
```
This produces an empty line.
  
### **Experiment B** -- Exported environment variable
```Bash
export LD_LIBRARY_PATH=../z_01_constructing_shared_libraries/build
```
  
Now, we inspect the variable:
```Bash
echo "$LD_LIBRARY_PATH"
```
#### **Output:**
```Bash
../z_01_constructing_shared_libraries/build
```  
  
And now, we run:
```Bash
./build/main

echo $?
```
#### **Output:**
```Bash
16
```  
  
and again... 

```Bash
./build/main

echo $?
```
#### **Output:**
```Bash
16
```  
  
Now we can inspect our executable again using `ldd`:
```Bash
ldd build/main
```
> Remember: Before, when we inspected with `ldd`, before exporting our `LD_LIBRARY_PATH` environment variable, we got the output:
>> linux-vdso.so.1 (0x0000\*\*\*\*\*\*\*\*\*000)  
libnumbers.so => not found  
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000\*\*\*\*\*\*\*00000)  
/lib64/ld-linux-x86-64.so.2 (0x0000\*\*\*\*\*\*\*\*\*000)  

Now when listing our dynamic dependencies(with `ldd`), we should get a different result.  

Inspecting our executable's dynamic, run time, dependencies:
```Bash
ldd ./build/main
```  
#### **Output:**
```bash
 linux-vdso.so.1 (0x0000*********000)
 libnumbers.so => ../z_01_constructing_shared_libraries/build/libnumbers.so (0x0000*********000)
 libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000*********000)
 /lib64/ld-linux-x86-64.so.2 (0x0000*********000)
``` 
> Important: Using `export`, to export an environment variable, is still temporary. Meaning that when you close/reopen the terminal, your `export` variables will be wiped.  
  
### **Experiment C** -- Removing the environment variable
To `unset` an environment variable, we use:
```Bash
unset LD_LIBRARY_PATH
```
Then run:
```Bash
./build/main
ldd build/main
```
#### **Output:**
```Bash
./build/main: error while loading shared libraries: libnumbers.so: cannot open shared object file: No such file or directory
```
```Bash
linux-vdso.so.1 (0x0000*********000)
libnumbers.so => not found
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000*******00000)
/lib64/ld-linux-x86-64.so.2 (0x0000*********000)
```
## What we've established
```mermaid

flowchart TD
    subgraph BUILD["Build Time"]
        A["main.o"] --> C["Linker"]
        B["libnumbers.so"] --> C
        L["-L: Library search directory"] -.-> C
        C --> D["Executable"]
        D --> N["DT_NEEDED: libnumbers.so"]
    end

    subgraph RUN["Runtime"]
        N --> E["Dynamic Loader"]
        P["LD_LIBRARY_PATH"] -.-> E
        E --> F{"Library located?"}
        F -->|Yes| G["Load shared library"]
        G --> H["Program execution"]
        F -->|No| I["Loading error"]
    end

```  
|Mechanism|	Used by|	When|
|:-|:-|:-|
|-L|	Linker|	Link time|
|-l|	Linker|	Link time|
|DT_NEEDED|	Dynamic loader|	Runtime|
|LD_LIBRARY_PATH|	Dynamic loader|	Runtime|  
  
## What we sould consider before moving forward...  
  
Using LD_LIBRARY_PATH works, but it requires us to configure the environment separately from the executable.  
  
Wouldn't it be convenient if the executable itself contained information about where the dynamic loader should search for its shared libraries?  
  
That's precisely what **RPATH** and **RUNPATH** allow us to do.  

## Methods used so far... 
  
|Method|	Scope|	Result|
|:-|:-|:-|
|LD_LIBRARY_PATH=... ./build/main|	Single command|	Success|
|export LD_LIBRARY_PATH=...|	Current shell and its child processes|	Success|
|unset LD_LIBRARY_PATH|	Variable removed|	Loading failure|  
  
Before removing the environment variable:
```Bash
libnumbers.so => ../z_01_constructing_shared_libraries/build/libnumbers.so
```  
  
After unsetting the environment variable:
```Bash
libnumbers.so => not_found
```
Same executable. Same shared library. Different runtime environment.
---
# Embedded Runtime Search Paths