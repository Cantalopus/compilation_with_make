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
We've established two ways of communicating with two different components:
|Mechanism|	Component|	When|
|:-|:-|:-|
|-L|	Linker|	Link time|
|LD_LIBRARY_PATH|	Dynamic loader|	Runtime|  
  
Now we're going to introduce a third mechanism: **embedding a runtime search path directly into the executable.**  
  
## Introducing `-rpath`
Let's relink our executable, introducing one additional linker option. 
```Bash
g++ build/main.o \
    -L../z_01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,-rpath,../z_01_constructing_shared_libraries/build \
    -o build/main_runpath
```
### Breaking Down the new option
```Bash
-Wl,-rpath,../z_01_constructing_shared_libraries/build
```
|Component|	Meaning|
|:-|:-|
|-Wl,|	Pass arguments to the linker|
|-rpath|	Embed a runtime library search path|
|../01_constructing_shared_libraries/build|	Directory to search|  
  
> Notice: That we are specifying the same directory twice in our linking command, but for two entirely different purposes.  
  
```mermaid
flowchart TD
    A["Library directory"] --> B["-L"]
    A --> C["-rpath"]
    B --> D["Linker"]
    D --> E["Locate library at link time"]
    C --> F["Executable"]
    F --> G["Embedded runtime search path"]
    G --> H["Dynamic loader"]
    H --> I["Locate library at runtime"]
```  
## Inspecting the embedded information
We'll use `readelf` to compare our 2 executables.  
  
#### Original executable:
```Bash
readelf -d build/main | grep -E 'NEEDED|RPATH|RUNPATH'
```
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 ```  
   
#### New executable:
```Bash
readelf -d build/main_runpath | grep -E 'NEEDED|RPATH|RUNPATH'
```  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000001d (RUNPATH)            Library runpath: [../z_01_constructing_shared_libraries/build]
 ```  
   
> Notice: That we used the option `-rpath`, but the resulting ELF entry is called `RUNPATH`.  
>> That's not a mistake. There is a distinction between `RPATH` and `RUNPATH` that we'll investigate shortly.  

## Testing the executables  
We'll make sure our environment variable is still unset:
```Bash
unset LD_LIBRARY_PATH
```  

#### **Now we'll execute both programs:** 
```Bash
./build/main
```
#### **Output:**
```Bash
./build/main: error while loading shared libraries: libnumbers.so: cannot open shared object file: No such file or directory
```
#### **Now for build/main_runpath:**
```Bash
./build/main_runpath
echo $?
```
#### **Output:**
```Bash
16
```  
  
`./build/main_runpath` returns 16 without being required to set an environment variable.
  
## A potential problem... 
There is something intentionally flawed about the runtime search path we've embedded.  
  
It's a **relative path**.  
  
Consider our directory structure:  
```text
z_rework_sandbox
    ├── z_0001_the_construction_pipeline.md
    ├── z_0002_symtab_cmds.md
    ├── z_01_constructing_shared_libraries
    │   ├── build
    │   │   ├── add.o
    │   │   ├── libnumbers.so
    │   │   ├── multiply.o
    │   │   └── subtract.o
    │   └── src
    │       ├── add.cpp
    │       ├── main.cpp
    │       ├── multiply.cpp
    │       ├── numbers.h
    │       └── subtract.cpp
    └── z_02_linking_shared_libraries
        ├── build
        │   ├── main
        │   ├── main.o
        │   └── main_runpath
        └── src
            ├── main.cpp
            └── numbers.h
```  
  
Think about whether the embedded relative path is relative to:
- The location of the executable.
- The current working directory.  
  
This distinction will lead us directly into one of the most useful features of runtime library search paths:
`$ORIGIN`.  
  
#### **Running from the build directory:**
```Bash
~/.../build$  
  
./main_runpath
```
#### **Output:**
```Bash
./main_runpath: error while loading shared libraries: libnumbers.so: cannot open shared object file: No such file or directory
```  
  
Let's solve that problem using `$ORIGIN`.
  
## Introducing `$ORIGIN`  
  
`$ORIGIN` is a special token recognized by the dynamic loader. It expands to the directory containing the executable or shared object whose runtime search path is being evaluated.  
  
This allows us to specify a path relative to the **executable's location**, rather than the current working directory.  
  
Let's compare the two approaches.  
  
|**Runtime search path**| **Relative to**|
|:-|:-|
|../lib|	Current working directory|
|$ORIGIN/../lib|	Executable's directory (when embedded in the executable)|
|/usr/local/lib|	Absolute filesystem location|  
  
#### Our current directory structure
```text
z_rework_sandbox
    ├── z_0001_the_construction_pipeline.md
    ├── z_0002_symtab_cmds.md
    ├── z_01_constructing_shared_libraries
    │   ├── build
    │   │   ├── add.o
    │   │   ├── libnumbers.so
    │   │   ├── multiply.o
    │   │   └── subtract.o
    │   └── src
    │       ├── add.cpp
    │       ├── main.cpp
    │       ├── multiply.cpp
    │       ├── numbers.h
    │       └── subtract.cpp
    └── z_02_linking_shared_libraries
        ├── build
        │   ├── main
        │   ├── main.o
        │   └── main_runpath
        └── src
            ├── main.cpp
            └── numbers.h
```  
  
Since our executable resides inside `z_02_linking_shared_libraries/build/`, we need to travel **up two directories** before entering `z_01_constructing_shared_libraries/`.  
```mermaid
flowchart TD
    A["$ORIGIN<br/>z_02_linking_shared_libraries/build"]
    A -->|".."| B["z_02_linking_shared_libraries"]
    B -->|".."| C["z_rework_sandbox"]
    C --> D["z_01_constructing_shared_libraries"]
    D --> E["build"]
    E --> F["libnumbers.so"]
```  
 
## Linking with `$ORIGIN`
Return to the root of `z_02_linking_shared_libraries/build/`. If still in `build/`.  
  
#### **Run:**
```Bash
g++ build/main.o \
    -L../z_01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,-rpath,'$ORIGIN/../../z_01_constructing_shared_libraries/build' \
    -o build/main_origin
```  
  
> Important: Pay particular attention to the single quotes.
>> '$ORIGIN/../../z_01_constructing_shared_libraries/build'
>>> We don't want Bash to expand `$ORIGIN` as a shell variable. We want the literal characters `$ORIGIN` embedded into the executable so that the dynamic loader can expand them at runtime.  
  
## Inspecting the executable
```Bash
readelf -d build/main_origin | grep RUNPATH
```
#### **Output:**
```Bash
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN/../../z_01_constructing_shared_libraries/build]
```  
  
> Notice: That `$ORIGIN` is preserved literally in the ELF file.  
  
## Testing from different working directories  
  
#### **Experiment A**-- Project directory
```Bash
./build/main_origin
echo $?
```  
#### **Output:**
```Bash
16
```  
#### **Experiment B**-- run from Build directory `./build`
```Bash
cd build
./main_origin
echo $?
```
#### **Output:**
```Bash
16
```  
#### **Experiment C**-- run from Parent directory of both projects
```Bash
cd ../..  

./z_02_linking_shared_libraries/build/main_origin
echo $?
```
#### **Output:**
```Bash
16
```  
  
All three return `16`.  
  
> Because $ORIGIN is evaluated at runtime, rather than being replaced with an absolute path at link time. We've effectively made our executable and its shared library relocatable as a directory structure.  
  
## RPATH vs. RUNPATH  
We supplied the linker with:
```Bash
-Wl,-rpath,'$ORIGIN/../../z_01_constructing_shared_libraries/build'
```
But `readelf` reported:
```Bash
0x000000000000001d (RUNPATH) Library runpath: [...]
```  
Why did we specify `rpath` but end up with `RUNPATH`?  
  
There are actually two distinct entries that can be stored in the dynamic section of an ELF file.  
  
|**ELF dynamic tag**|	**Description**|
|:-|:-|
|DT_RPATH|	Older runtime library search mechanism|
|DT_RUNPATH|	Newer runtime library search mechanism|  
  
Both provide directories for the dynamic loader to search, but there are some important behavioral differences.  
  
## Controlling which tag is generated  
GNU `ld` provides the following options:  
  
|**Linker option**|	**Meaning**|
|:-|:-|
|--enable-new-dtags|	Enable newer dynamic tags, producing DT_RUNPATH when using -rpath|
|--disable-new-dtags|	Disable newer dynamic tags, producing DT_RPATH when using -rpath|  
  
> The term **dtags** refers to dynamic tags -- entries in the ELF dynamic section  
  
We'll deliberately construct two executables so we can compare their behavior.  
  
From working directory `.../z_02_linking_shared_libraries/`
  
#### **Experiment A** -- Generate RPATH  
```Bash
g++ build/main.o \
    -L../z_01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,--disable-new-dtags \
    -Wl,-rpath,'$ORIGIN/../../z_01_constructing_shared_libraries/build' \
    -o build/main_rpath
```  
  
#### **Experiment B** -- Generate RUNPATH
```Bash
g++ build/main.o \
    -L../z_01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,--enable-new-dtags \
    -Wl,-rpath,'$ORIGIN/../../z_01_constructing_shared_libraries/build' \
    -o build/main_runpath
```
  
## Visualizing the linking operation
```mermaid
flowchart TD
    A["Linker option: -rpath"] --> B{"New dynamic tags enabled?"}

    B -->|"--disable-new-dtags"| C["DT_RPATH"]
    B -->|"--enable-new-dtags"| D["DT_RUNPATH"]

    C --> E["build/main_rpath"]
    D --> F["build/main_runpath"]

    E --> G["Dynamic loader"]
    F --> G

    G --> H["Runtime library search"]
```  
  
## Inspecting the executables
#### **Let's verify what the linker actually generated.**
```Bash
readelf -d build/main_rpath | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000000f (RPATH)              Library rpath: [$ORIGIN/../../z_01_constructing_shared_libraries/build]  
 ```  
   
#### **Now, we'll verify RUNPATH.**
```Bash
readelf -d build/main_runpath | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```  
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN/../../z_01_constructing_shared_libraries/build]
 ```  
   
#### **Then run both:**
```Bash
unset LD_LIBRARY_PATH

./build/main_rpath
echo $?

./build/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
16
16
```  

Both return 16.  

## Why do we have two mechanisms?
There are two primary behavioral difference that we'll investigate.  

|**Behavior**|	**RPATH**|	**RUNPATH**|
|:-|:-|:-|
|Relative priority over LD_LIBRARY_PATH|	Higher|	Lower|
|Applies to indirect library dependencies|	Yes, through inherited searching|	No|
|Generally preferred in modern builds|	No|	Yes|
|Supports $ORIGIN|	Yes|	Yes|  
  
This table describes the normal behavior of the Linux glibc dynamic loader, assuming ordinary execution and the respective tag being used alone.  
  
Rather than simply memorizing these differences, We'll **demonstrate them experimentally**.  
  
In our next experiment, we'll construct an alternative version of libnumbers.so that returns a different value from `add()`, We'll then use `LD_LIBRARY_PATH` to see whether we can overide the library selected by each executable.  
  
## Testing search priority
  
#### **Let's create our alternate library location:**
```Bash
mkdir build-alternative

cp ../z_01_constructing_shared_libraries/build/libnumbers.so \
    ./build-alternative/
```
  
We now have two locations containing identical copies of `libnumbers.so`.  
  
```mermaid
flowchart TD
    A["main_rpath"] --> C["Dynamic loader"]
    B["main_runpath"] --> C

    D["Original libnumbers.so<br/>Embedded search path"] --> E{"Which library takes priority?"}
    F["Alternate libnumbers.so<br/>LD_LIBRARY_PATH"] --> E

    C --> E
```  
  
#### **Experiment A** -- RPATH
```Bash
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_rpath
```  
  
#### **Experiment B** -- RUNPATH
```Bash
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_runpath
```  
  
Both executables now have two potential locations from which to load `libnumbers.so`:
```mermaid

flowchart TD
    A["Executable"] --> B["Dynamic loader"]
    B --> C{"Which search path takes precedence?"}

    C --> D["Embedded runtime search path"]
    C --> E["LD_LIBRARY_PATH"]

    D --> F["z_01_constructing_shared_libraries/build/libnumbers.so"]
    E --> G["build-alternative/libnumbers.so"]

```  
Remember, `$PWD` is a shell variable containing your current working directory, whereas `$ORIGIN` is a token interpreted by the dynamic loader.  
  
**Before running the commands, what do we expect will happen?  
  
|Executable	|Original library|	Alternative library|
|:-|:-|:-|
|main_rpath|	?|	?|
|main_runpath|	?|	?|  
  
#### **Experiment A** -- RPATH **results:**
```Bash
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_rpath
```  
#### **Output:**
```Bash
linux-vdso.so.1 (0x0000757beaabc000)
libnumbers.so => /home/.../build/libnumbers.s(0x0000757beaaaa000)
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6(0x0000757bea800000)
/lib64/ld-linux-x86-64.so.2 (0x0000757beaabe000)
```
> Notice: /build/libnumbers  
  
#### **Experiment B** -- RUNPATH **results:**
```Bash
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_runpath
```  
  
#### **Output:**
```Bash
linux-vdso.so.1 (0x0000716c2f433000)
libnumbers.so => /home/.../build-alternative/libnumbers.so (0x0000716c2f421000)
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000716c2f000000)
/lib64/ld-linux-x86-64.so.2 (0x0000716c2f435000)
```  
  
> Notice: /build-alternative/libnumbers.so  
  
That's the behavioral differnce between `RPATH` and `RUNPATH`.  
  
> Important: The embedded path isn't actually modified or replaced by `LD_LIBRARY_PATH`. The difference is the order in which the dynamice loader searches those paths.  
```mermaid
flowchart TD
    subgraph RPATH["main_rpath"]
        direction TB
        A["Dynamic Loader"] --> B["1. DT_RPATH"]
        B -->|"Library found"| C["Original library selected"]
        B -.->|"If not found"| D["2. LD_LIBRARY_PATH"]
        D -->|"Library found"| E["Alternative library selected"]
    end

    subgraph RUNPATH["main_runpath"]
        direction TB
        F["Dynamic Loader"] --> G["1. LD_LIBRARY_PATH"]
        G -->|"Library found"| H["Alternative library selected"]
        G -.->|"If not found"| I["2. DT_RUNPATH"]
        I -->|"Library found"| J["Original library selected"]
    end

    classDef embedded fill:#2563eb20,stroke:#2563eb
    classDef environment fill:#d9770620,stroke:#d97706
    classDef selected fill:#16a34a20,stroke:#16a34a,stroke-width:2px
    classDef fallback fill:#64748b15,stroke:#64748b,stroke-dasharray:5 5

    class B,I embedded
    class D,G environment
    class C,H selected
    class E,J fallback
```
> Important: As we can see, when using `RPATH`, `LD_LIBRARY_PATH` is still searched only if a dynamic-tag `DT_RPATH` is not found. Using `DT_RUNPATH`, `LD_LIBRARY_PATH` is searched **BEFORE** the dynamic-tag `DT_RUNPATH` is read. So, the flags `--disable-new-dtags` and `--enable-new-dtags` will affect how the dynamic loader searches for an embedded path.  
  
## RUNPATH and fallback behavior  
Before we move on to transitive library dependencies, let's finish our current experiment by investigating what happens when a higher-priority search path doesn't contain the required library.  
  
|Search priority|	Mechanism|	Directory|
|:-|:-|:-|
|1|	LD_LIBRARY_PATH|	Supplied through the environment|
|2|	DT_RUNPATH|	$ORIGIN/../../z_01_constructing_shared_libraries/build|  
  
#### **Experiment A** -- Valid environment search path
```Bash
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_runpath
```  
  
#### **Experiment B** -- Invalid environment search path
```Bash
LD_LIBRARY_PATH="$PWD/nonexistent_directory" ldd build/main_runpath
```  
  
#### **Experiment C** -- No environment search path
```Bash
unset LD_LIBRARY_PATH

ldd build/main_runpath
```  
  
We haven't changed our executable or either copy of shared library.  

### **Dynamic loader search procedure**
This diagram illistrates the search procedure for an executable containing `DT_RUNPATH`.
```mermaid
flowchart TD
    A["DT_NEEDED: libnumbers.so"] --> B["Search LD_LIBRARY_PATH"]

    B --> C{"Library found?"}
    C -->|Yes| LOAD["Load shared library"]
    C -->|No| D["Search DT_RUNPATH"]

    D --> E{"Library found?"}
    E -->|Yes| LOAD
    E -->|No| F["Search /etc/ld.so.cache"]

    F --> G{"Library found?"}
    G -->|Yes| LOAD
    G -->|No| H["Search default system directories"]

    H --> I{"Library found?"}
    I -->|Yes| LOAD
    I -->|No| ERROR["Shared library loading error"]

    classDef search fill:#2563eb20,stroke:#2563eb
    classDef decision fill:#d9770620,stroke:#d97706
    classDef success fill:#16a34a20,stroke:#16a34a
    classDef failure fill:#dc262620,stroke:#dc2626

    class B,D,F,H search
    class C,E,G,I decision
    class LOAD success
    class ERROR failure
```  
> This illustrates the normal search procedure on our Linux system for a named dependency when `RUNPATH` is present.  
  
#### **Question**
Which library do you expect the loader to select in each experiment?
|**Experiment**|**LD_LIBRARY_PATH**|**Expected result**|
|:-|:-|:-|
|A|	Valid directory|	?|
|B|	Nonexistent directory|	?|
|C|	Unset|	?|  
Does LD_LIBRARY_PATH replace the embedded RUNPATH, or does it merely provide another directory to search before it?  
  
Remember what your `readelf` output showed:
```text
0x0000000000000001 (NEEDED) Shared library: [libnumbers.so]
0x0000000000000001 (NEEDED) Shared library: [libc.so.6]
0x000000000000001d (RUNPATH) Library runpath: [$ORIGIN/../../z_01_constructing_shared_libraries/build]
 ```  
|Search mechanism|	Directory|
|:-|:-|
|`LD_LIBRARY_PATH` (Experiment A)|	`build-alternative/`|
|`DT_RUNPATH`|	`../../z_01_constructing_shared_libraries/build/` relative to `$ORIGIN`|  
  
Therefore, the expected results are:
  
|Experiment|	Mechanism that finds the library|	Library selected|
|:-|:-|:-|
A|	LD_LIBRARY_PATH|	Alternative|
B|	DT_RUNPATH|	Original|
C|	DT_RUNPATH|	Original|  
  
### Visualizing the three experiments(RUNPATH)
```mermaid
flowchart TD
    subgraph A["Experiment A"]
        direction TB
        A1["LD_LIBRARY_PATH"] --> A2["build-alternative/"]
        A2 -->|"Found"| A3["Alternative libnumbers.so"]
    end

    subgraph B["Experiment B"]
        direction TB
        B1["LD_LIBRARY_PATH"] --> B2["nonexistent_directory/"]
        B2 -->|"Not found"| B3["DT_RUNPATH"]
        B3 --> B4["Original libnumbers.so"]
    end

    subgraph C["Experiment C"]
        direction TB
        C1["LD_LIBRARY_PATH is unset"] --> C2["DT_RUNPATH"]
        C2 --> C3["Original libnumbers.so"]
    end

    classDef env fill:#d9770620,stroke:#d97706
    classDef runpath fill:#2563eb20,stroke:#2563eb
    classDef found fill:#16a34a20,stroke:#16a34a
    classDef missing fill:#dc262620,stroke:#dc2626

    class A1,B1,C1 env
    class B3,C2 runpath
    class A3,B4,C3 found
    class B2 missing
```  
> Important: **`LD_LIBRARY_PATH` does not replace `DT_RUNPATH'; it takes search priority over it**.  
  
### Let's verify  
```Bash
# Experiment A
LD_LIBRARY_PATH="$PWD/build-alternative" ldd build/main_runpath

# Experiment B
LD_LIBRARY_PATH="$PWD/nonexistent_directory" ldd build/main_runpath

# Experiment C
unset LD_LIBRARY_PATH
ldd build/main_runpath
```  
  
#### **Experiment A - Output:**
```Bash
libnumbers.so => /home/.../build-alternative/libnumbers.so
```
#### **Experiment B - Output:**
```Bash
libnumbers.so => /home/.../build/libnumbers.so
```
#### **Experiment C - Output:**
```Bash
libnumbers.so => /home/.../build/libnumbers.so
```  
  

  
