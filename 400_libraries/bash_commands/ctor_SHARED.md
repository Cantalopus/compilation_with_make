

---
---
---
---
## **\*\*\*Notes in this section are incomplete and incorrect\*\*\***
---
---
---
---
# Linking(Compiletime)
## Compile[ *.o ]  
### Construct our object files:
```Bash
g++ -fPIC -c src/add.cpp      -o build/add.o
g++ -fPIC -c src/subtract.cpp -o build/subtract.o
g++ -fPIC -c src/multiply.cpp -o build/multiply.o
```
## Configure[ *.so ]
### Creating the shared library from object files:
```Bash
g++ -shared build/add.o \
            build/subtract.o \
            build/multiply.o \
            -o build/libnumbers.so
```  
## Linking[ *.exe ]  
```Bash
g++ build/main.o \
    -L../01_constructing_shared_libraries/build \
    -lnumbers \
    -o build/main
```
# Linking(Runtime)
#### Using a immediatly temporary environment variable:
```Bash
LD_LIBRARY_PATH=../01_constructing_shared_libraries/build ./build/main
```
---
#### Using a shell session temporary environment variable:
```Bash
export LD_LIBRARY_PATH=../01_constructing_shared_libraries/build
```
---
# **Option 2** Linking(Compiletime)
Embedding a runtime search path into our executable:
```Bash
g++ build/main.o \
    -L../01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,-rpath,../01_constructing_shared_libraries/build \
    -o build/main_runpath
```
# **Option 3** Linking(Compiletime)

```Bash
g++ build/main.o \
    -L../01_constructing_shared_libraries/build \
    -lnumbers \
    -Wl,-rpath,'$ORIGIN/../../01_constructing_shared_libraries/build' \
    -o build/main_origin
```
---
### 1. Programs involved in compiling, linking, and loading
These programs perform different jobs in the process of building and running a program. The compiler driver, `g++`, coordinates the build tools; the link editor, `ld`, performs build-time linking; and the dynamic linker, commonly referred to as `ld.so`, handles shared libraries when a dynamically linked program runs.
|Program|Responsibility|
|:-|:-|
|`ld`	|Link editor — performs linking at build time.|
|`ld.so`	|Dynamic linker/loader — loads shared libraries and performs dynamic linking at runtime.|
|`g++`	|Compiler driver — coordinates the compilation process, including invoking the build-time linker.|
> This diagram shows the tools and their responsibilities. Notice that shared libraries participate during both linking and execution.
```Mermaid
flowchart TD
    Driver("g++: compiler driver") -.->|invokes| Compile("Compiler and assembler")
    Driver -.->|invokes| Link("ld: link editor")

    Source["C++ source files"] --> Compile
    Compile --> Objects["Relocatable object files"]
    Objects --> Link

    Libraries["Shared libraries"] -->|link-time inputs| Link
    Link --> Exe["Dynamically linked executable"]

    Exe -->|when launched| Loader("ld.so: dynamic linker")
    Libraries -->|runtime inputs| Loader
    Loader --> Process["Running process"]
```
> The two arrows leaving `g++` help explain why we use that same command for both compiling source files and linking existing object files.
---
### 2. Compilation and code-generation options
These options control how source files are processed or what properties the generated code has. For example, `-c` tells the compiler driver to stop after producing object files, while `-fPIC` controls the generation of position-independent code. The resulting object files can then be passed to a separate linking step.
|Option|Meaning|What it does|
|:-|:-|:-|
| `-E` |Preprocess only |Stops after preprocessing, producing preprocessed source code.
| `-S` |Compile to assembly |Stops after compilation, producing assembly code without assembling it.
| `-c` |Compile without linking |Stops after assembly, producing a relocatable object file.
| `-o` |Output file|Specifies the name and optionally the location of the output file.
|`-fPIC`	|Position Independent Code|Generates position-independent code suitable for shared libraries.|
|`-fpic`	|Position Independent Code|	Generates position-independent code suitable for shared libraries; on some targets, it has size restrictions that `-fPIC` avoids.|
|`-fPIE`	|Position Independent Executable|Generates position-independent code intended for executables.|
|`-fpie`	|Position Independent Executable|Similar to -fPIE, with potential target-specific differences.|
|`-fvisibility=hidden`	|Symbol visibility|Makes symbols hidden by default, allowing explicit control over which symbols a library exports.|
> Each command produces the file immediately below it. `-E`, uppercase `-S`, and `-c` select stopping points; `-o` names the output.
```Mermaid
flowchart TD
    Source["main.cpp: C++ source"]
    Preprocessed["main.ii: preprocessed C++"]
    Assembly["main.s: assembly source"]
    Object["main.o: relocatable object file"]
    Exe["main: executable"]

    Source -->|"g++ -E main.cpp -o main.ii"| Preprocessed
    Preprocessed -->|"g++ -S main.ii -o main.s"| Assembly
    Assembly -->|"g++ -c main.s -o main.o"| Object
    Object -->|"g++ main.o -o main"| Exe
```
> These are separate invocations so we can inspect every intermediate file. You can also start directly from source:
```Bash
g++ -S main.cpp -o main.s
```
> That command performs preprocessing and compilation, then stops with assembly output.
> The two arrows leaving g++ help explain why we use that same command for both compiling source files and linking existing object files.
```Mermaid
flowchart TD
    Source["C++ source"] --> Compiler("Compilation and assembly with -c")
    Visibility["-fvisibility=hidden"] -.->|sets default visibility| Compiler

    Compiler -->|"-fPIC or -fpic"| PIC["Object file containing PIC"]
    Compiler -->|"-fPIE or -fpie"| PIE["Object file intended for PIE"]

    PIC -->|"link with -shared"| Shared["Shared library"]
    PIE -->|"link with -pie"| Exe["Position-independent executable"]
```
> These are separate invocations so we can inspect every intermediate file. You can also start directly from source:
```Bash
g++ -S main.cpp -o main.s
```
> That command performs preprocessing and compilation, then stops with assembly output.
> Here the useful relationship is between the kind of code generated during compilation and its typical use during linking. The object-file branches below assume compilation with `-c`.
```Mermaid
flowchart TD
    Source["C++ source"] --> Compiler("Compilation and assembly with -c")
    Visibility["-fvisibility=hidden"] -.->|sets default visibility| Compiler

    Compiler -->|"-fPIC or -fpic"| PIC["Object file containing PIC"]
    Compiler -->|"-fPIE or -fpie"| PIE["Object file intended for PIE"]

    PIC -->|"link with -shared"| Shared["Shared library"]
    PIE -->|"link with -pie"| Exe["Position-independent executable"]
```
> These are typical pairings. PIC object files can also be linked into executables. The visibility option is an additional setting that can be combined with either branch.
---
### 3. Linking options accepted by the compiler driver
These options can be supplied directly to `g++` to configure the linking step. They control matters such as the output type, library selection, and arguments passed to the linker. A `g++` command can perform linking using existing object files, without compiling any source files during that invocation.
|Option|	Meaning|	What it does|
|:-|:-|:-|
|`-shared`|	Shared object|	Produces a shared library.|
|`-L<path>`|	Library search directory|	Adds a build-time library search directory.|
|`-l<name>`|	Library|	Requests linking against lib<name>.so or lib<name>.a, normally preferring the shared library within a searched directory.|
|`-static`|	Static linking|	Prevents linking against shared libraries.|
|`-pie`	|Position-independent executable|	Produces a position-independent executable.|
|`-no-pie`|	Non-PIE executable|	Prevents producing a position-independent executable.|
|`-rdynamic`|	Export dynamic symbols|	Makes additional executable symbols available in the dynamic symbol table.|
|`-Wl,<options>`|	Forward to linker|	Passes comma-separated arguments directly to the linker.|
|`-Xlinker <option>`|	Forward to linker|	Passes an individual argument directly to the linker.|
> This diagram shows how options supplied to `g++` configure the linker invocation. Object files and selected libraries then become inputs to `ld`.
```Mermaid
flowchart TD
    LibraryOptions["Library options: -L and -l"] -.-> Driver("g++: prepares link invocation")
    OutputOptions["Output and export options: -shared, -pie, -rdynamic, ..."] -.-> Driver
    Forward["Forwarding: -Wl,... or -Xlinker"] -.-> Driver

    Driver -.->|invokes with arguments| Linker("ld")
    Objects["Object files"] --> Linker
    Libraries["Selected libraries"] --> Linker

    Linker --> Result["Executable or shared library"]
```
> The table can retain the full list of options; this diagram establishes how those options reach the linking step.
---
### 4. Options passed to the GNU linker
These options instruct the build-time linker, `ld`. When linking through `g++`, they can be forwarded using `-Wl`, or `-Xlinker`. Some affect the linking operation itself; others cause information to be recorded in the output file for use during execution.  
  
For example, the linker option:
```Bash
-rpath=<path>
```
can be supplied through `g++`as:
```Bash
-Wl,-rpath,<path>
```
|Linker option| What it does|
|:-|:-|
|`-rpath=<path>`|	Records a runtime library search directory in the output ELF file.|
|`-rpath-link=<path>`|	Helps locate indirect shared library dependencies during linking, without recording the path for runtime use.|
|`-soname=<name>`|	Sets the shared library's internal dependency name.|
|`--enable-new-dtags`|		Enables newer dynamic tags; with `-rpath`, records the search path using `DT_RUNPATH`.|
|`--disable-new-dtags`|	Disables newer dynamic tags; with `-rpath`, records the search path using `DT_RPATH`.|
|`--as-needed`|	Records shared library dependencies only when they satisfy the linker's requirements at that point in the link.|
|`--no-as-needed`|	Disables the above filtering of shared library dependencies.|
|`-Bstatic`|	Selects static libraries for subsequent `-l` options.|
|`-Bdynamic`|		Allows shared libraries in subsequent `-l` searches, normally preferring them when available.|
|`-z defs`|	Reports unresolved references from regular object files, even when constructing a shared library.|
> The SONAME branch applies when building a shared library.
```Mermaid
flowchart TD
    Path["-rpath supplies a runtime search path"] --> Mode{"Dynamic-tag mode"}

    Mode -->|"--enable-new-dtags"| Runpath["DT_RUNPATH"]
    Mode -->|"--disable-new-dtags"| Rpath["DT_RPATH"]

    Runpath --> ELF["Output ELF file"]
    Rpath --> ELF

    Name["-soname supplies a shared-library name"] --> Soname["DT_SONAME"]
    Soname --> ELF
```
> This makes the connection between the spelling `-rpath` and the two possible tags visible. The dynamic-tag switches choose how a supplied path is recorded.
---
### 5. ELF dynamic tags: information stored in the binary
ELF means **Executable and Linkable Format**. Dynamic tags identify kinds of entries in an ELF file’s dynamic section, usually named `.dynamic`. These entries hold information such as dependency names, search paths, addresses, sizes, and linking flags. They are generally written during linking and consulted by the dynamic linker during loading and execution.
|Dynamic tag|	Meaning|	What it describes|
|:-|:-|:-|
|`DT_NEEDED`	|Needed library|	A direct shared library dependency.|
|`DT_SONAME`	|Shared Object Name|	The internal dependency name of a shared library.|
|`DT_RPATH`	|Runtime search path|	Legacy embedded library search directories.|
|`DT_RUNPATH`	|Runtime search path|	Newer embedded library search directories.|
|`DT_FLAGS`	|Dynamic flags|	Flags controlling certain dynamic linking behaviors.|
|`DT_FLAGS_1`	|Additional dynamic flags|	Additional properties and dynamic linking behavior flags.|
|`DT_STRTAB`	|String table|	Location of the dynamic string table.|
|`DT_SYMTAB`	|Symbol table|	Location of the dynamic symbol table.|
|`DT_STRSZ`	|String table size|	Size of the dynamic string table.|
|`DT_SYMENT`	|Symbol entry size|	Size of an individual symbol table entry.|
|`DT_NULL`	|Null entry|	Marks the end of the dynamic array.|
> The surrounding box is useful here: it shows that these entries belong **inside the ELF file**. The linker writes them, and the dynamic linker reads them. This is a conceptual diagram of selected entries, rather than a byte layout.
```Mermaid
flowchart TD
    Linker("Build-time linker")

    subgraph ELF["Dynamic section of an ELF file"]
        Need["DT_NEEDED: dependency names"]
        Paths["DT_RUNPATH: search directories"]
        Tables["DT_SYMTAB and DT_STRTAB: table locations"]
    end

    Linker -->|writes| Need
    Linker -->|writes| Paths
    Linker -->|writes| Tables

    Need -->|read by| Loader("Runtime dynamic linker")
    Paths -->|read by| Loader
    Tables -->|read by| Loader

    Loader --> Process["Dependencies loaded and references resolved as required"]
```
> For entries such as `DT_NEEDED`, the entry refers to a string in the dynamic string table.
---
### 6. Build-time environment variables
These are named values supplied to build tools through their process environment. The program listed under Read by interprets the variable during the build. The effect can extend beyond building: for example, GNU `ld` can use `LD_RUN_PATH` to record a search path that will later be used at runtime.
|Variable|	Read by|	What it does|
|:-|:-|:-|
|`LIBRARY_PATH`|	GCC driver|	Supplies additional library search directories during linking.|
|`LD_RUN_PATH`|	GNU ld|	Supplies a runtime search path to embed when no explicit -rpath option is provided.|
> This diagram highlights a distinction that can otherwise be confusing: when a variable is read and when its effects are used can be different.
```Mermaid
flowchart TD
    LibraryPath["LIBRARY_PATH"] -.->|additional library directories| Driver("g++")
    Driver -.->|invokes| Linker("ld")

    RunPath["LD_RUN_PATH"] -.->|runtime path when -rpath is absent| Linker
    Inputs["Object files and libraries"] --> Linker

    Linker --> ELF["Executable with recorded runtime path"]
    ELF -->|path consulted later| Loader("Dynamic linker")
```
> `LIBRARY_PATH` helps with library discovery during linking. `LD_RUN_PATH` can supply a path that the linker records for later runtime use.
---
### 7. Runtime environment variables
These variables influence the dynamic linker during program execution. They can affect library searches, preloading, symbol binding, or diagnostic output. Their values come from the process environment and do not rewrite the program’s stored ELF metadata.
|Variable|	Read by|	What it does|
|:-|:-|:-|
|`LD_LIBRARY_PATH`|	Dynamic linker|	Supplies additional runtime library search directories.|
|`LD_PRELOAD`|	Dynamic linker|	Requests that specified shared objects be loaded before ordinary dependencies.|
|`LD_BIND_NOW`|	Dynamic linker|	Forces eager symbol binding instead of lazy binding.|
|`LD_DEBUG`|	Dynamic linker|	Enables diagnostic output about dynamic linking operations.|
|`LD_DEBUG_OUTPUT`|	Dynamic linker|	Redirects dynamic linking diagnostics to files.|
|`LD_AUDIT`|	Dynamic linker|	Loads shared objects that monitor dynamic linking events.|
> The environment provides another input to the loader alongside the executable’s metadata. It can also enable diagnostic output during execution.
```Mermaid
flowchart TD
    Environment["Environment supplied when launching ./main"] -.->|LD_* settings| Loader("Dynamic linker")
    ELF["Executable and its ELF metadata"] --> Loader

    Loader -->|loads dependencies| Process["Program execution"]
    Loader -->|LD_DEBUG enabled| Diagnostics["Loader diagnostic output"]
```
> For example:
```Bash
LD_LIBRARY_PATH=./lib LD_DEBUG=libs ./main
```
---
### 8. Dynamic string tokens
These are placeholders that the dynamic linker expands in supported strings, including certain embedded search paths and environment-variable values. Preserve the literal token when passing it through the shell—for example, `'$ORIGIN/lib'`—so the loader can expand it later. $ORIGIN refers to the relevant executable or shared object’s directory, rather than the current working directory.
|Token|	Alternative syntax|	What it expands to|
|:-|:-|:-|
|$ORIGIN|	`${ORIGIN}`|	Directory containing the relevant executable or shared object.|
|$LIB|	`${LIB}`|	Architecture- and system-dependent library directory name.|
|$PLATFORM|	`${PLATFORM}`|	Platform string supplied to the dynamic loader, when available.|
> Here, $ORIGIN is expanded using the executable’s directory. For a shared library’s own `RUNPATH`, that library’s directory supplies the origin.
```Mermaid
flowchart TD
    Exe["Executable: /opt/demo/bin/main"] -->|containing directory| Origin["$ORIGIN = /opt/demo/bin"]

    Stored["Stored RUNPATH: $ORIGIN/../lib"] --> Expand("Dynamic linker expands tokens")
    Origin --> Expand

    Expand --> Directory["Search directory: /opt/demo/lib"]
    Directory --> Search["Search for required shared libraries"]
```
> Preserve the token when passing it through the shell:
```Bash
-Wl,-rpath,'$ORIGIN/../lib'
```
---
### 9. How the mechanisms fit together
This table brings the preceding categories together for quick reference. Use it to identify a mechanism’s category, the stage at which it is used, and its purpose.
|Mechanism|	Category|	Stage|	Purpose|
|:-|:-|:-|:-|
|`-fPIC`|	Compiler option|	Compilation|	How to generate code|
|`-shared`|	Link option|	Linking|	What kind of file to produce|
|`-L`|	Link option|	Linking|	Where to find libraries|
|`-l`|	Link option|	Linking|	Which library to link against|
|`LIBRARY_PATH`|	Environment variable|	Linking|	Additional library search directories|
|`-Wl,`|	Driver option|	Linking|	How to forward linker arguments|
|`-rpath`|	Linker option|	Linking|	Record a runtime search path|
|`-soname`|	Linker option|	Linking|	Assign an internal library name|
|`DT_NEEDED`|	Dynamic tag|	Written during linking; read during loading/runtime.|	Which library is required|
|`DT_SONAME`|	Dynamic tag|	Written during linking; read during loading/runtime.|	Library's internal name|
|`DT_RPATH`|	Dynamic tag|	Written during linking; read during loading/runtime.|	Legacy runtime search path|
|`DT_RUNPATH`|	Dynamic tag|	WWritten during linking; read during loading/runtime.|	Modern runtime search path|
|`LD_LIBRARY_PATH`|	Environment variable|	Runtime|	Additional runtime search directories|
|`LD_PRELOAD`|	Environment variable|	Runtime|	Additional libraries to load early|
|`$ORIGIN`|	Dynamic string token|	Runtime expansion|	Object's containing directory|
|`$LIB`|	Dynamic string token|	Runtime expansion|	System-dependent library directory name|
|`$PLATFORM`|	Dynamic string token|	Runtime expansion|	Platform identifier|
> Assume `main.o` uses a symbol from `libnumbers.so`, whose SONAME is also `libnumbers.so`. With a layout containing `bin/main` and `lib/libnumbers.so`, we could link using:
```Bash
g++ main.o -L./lib -lnumbers \
    -Wl,--enable-new-dtags,-rpath,'$ORIGIN/../lib' \
    -o bin/main
```
> The dependency name and runtime search path are recorded separately.
```Mermaid
flowchart TD
    Select["-L./lib -lnumbers"] --> Linker("Build-time linker")
    Path["-rpath=$ORIGIN/../lib with --enable-new-dtags"] --> Linker
    Name["Library SONAME: libnumbers.so"] --> Linker

    subgraph Exe["Metadata in bin/main"]
        Needed["DT_NEEDED: libnumbers.so"]
        Runpath["DT_RUNPATH: $ORIGIN/../lib"]
    end

    Linker -->|records dependency| Needed
    Linker -->|records path| Runpath

    Needed --> Loader("Runtime dynamic linker")
    Runpath --> Loader
    Environment["LD_LIBRARY_PATH"] -.-> Loader

    Loader --> Library["Selected libnumbers.so loaded"]
```
> This gives the summary table a concrete example to refer back to.
---
### 10. Comparing embedded runtime search paths: DT_RPATH and DT_RUNPATH
Both entries specify runtime library search directories, but their precedence and treatment of indirect dependencies differ. This comparison describes ordinary glibc/Linux loading for dependency names without a slash. An object’s DT_RPATH is ignored when that object also contains DT_RUNPATH.
|Behavior|	DT_RPATH|	DT_RUNPATH|
|:-|:-|:-|
|Status|	Legacy|	Modern|
|Precedence over `LD_LIBRARY_PATH`|	Yes, when applicable|	No|
|Applies to indirect dependencies|	Can|	No|
|Recommended for new builds|	Generally no|	Yes|
> Arrows mean **continue if not found**. This comparison assumes an executable’s direct dependencies, ordinary glibc/Linux execution, and dependency names without slashes.
```Mermaid
flowchart TD
    subgraph Legacy["DT_RPATH present; DT_RUNPATH absent"]
        Rpath["DT_RPATH directories"] -->|if not found| EnvOld["LD_LIBRARY_PATH directories"]
        EnvOld -->|if not found| SystemOld["Cache, then default directories"]
    end

    subgraph Modern["DT_RUNPATH present"]
        EnvNew["LD_LIBRARY_PATH directories"] -->|if not found| Runpath["DT_RUNPATH directories"]
        Runpath -->|if not found| SystemNew["Cache, then default directories"]
    end
```
> if `main` needs `libA.so`, which needs `libB.so`, **`main`’s `RUNPATH` applies to finding `libA.so`; it is not inherited for finding `libB.so`.** That later search can use `libA.so`’s own `RUNPATH` or another applicable search mechanism.
---
### 11. Inspection and diagnostic commands
These commands help examine build products and observe tool behavior. For example, readelf -d displays stored dynamic-section information, LD_DEBUG=libs ./main runs the program with loader diagnostics, and g++ -### displays the build commands the driver would invoke without executing them.
|Command|	What it allows us to inspect|
|:-|:-|
|`file` \<`exe`\>|	Type of binary file.|
|`readelf` `-h` \<`file`\>|	ELF header.|
|`readelf` `-S` \<`file`\>|	ELF section headers.|
|`readelf` `-l` \<`file`\>|	ELF program headers.|
|`readelf` `-d` \<`file`\>|	ELF dynamic section.|
|`readelf` `-r` \<`file`\>|	Relocation entries.|
|`readelf` `--dyn-syms` \<`file`\>|	Dynamic symbol table.|
|`objdump` `-p` \<`exe`\>|	Binary-specific information, including dynamic entries.|
|`nm` `-DC` lib\<`name`\>.so|	Demangled dynamic symbols.|
|`ldd `\<`exe`\>|	Shared library dependency resolution.|
|`LD_DEBUG=libs` ./\<`exe`\>|	Actual runtime library search operations.|
|`LD_DEBUG=bindings` ./\<`exe`\>|	Runtime symbol binding operations.|
|`g++` `-###` ...|	Commands the compiler driver would invoke without executing them.|
> This diagram separates examining recorded information from observing an execution.
```Mermaid
flowchart TD
    ELF["ELF executable"] --> Inspect("readelf -d")
    Inspect --> Stored["Recorded dependencies and search paths"]

    ELF --> Loader("ld.so during ./main")
    Debug["LD_DEBUG=libs or LD_DEBUG=bindings"] -.-> Loader

    Loader --> Execution["Program execution"]
    Loader --> Observed["Actual library-search or symbol-binding diagnostics"]
```
> The table can also retain ```g++ -### ...```, which answers a third question: **which build-tool commands would the driver invoke?** It prints those commands without executing them.




  
```Mermaid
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
# RUNPATH behaivor example:
```Bash
capts@Bob-Standby-PC:~$ mkdir alt-build

capts@Bob-Standby-PC:~$ touch alt-build/add.cpp

capts@Bob-Standby-PC:~$ g++ -fPIC -shared alt-build/add.cpp -o alt-build/libnumbers.so

capts@Bob-Standby-PC:~$ nm -DC alt-build/libnumbers.so 
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
                 w __cxa_finalize
                 w __gmon_start__

capts@Bob-Standby-PC:~$ nm -DC ../01_constructing_shared_libraries/build/libnumbers.so
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
0000000000001127 T multiply(int, int)
0000000000001111 T subtract(int, int)
                 w __cxa_finalize
                 w __gmon_start__

capts@Bob-Standby-PC:~$ readelf -d ./build/main_origin | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN/../../01_constructing_shared_libraries/build]

capts@Bob-Standby-PC:~$ ./build/main_origin
capts@Bob-Standby-PC:~$ echo $?
15

capts@Bob-Standby-PC:~$ LD_LIBRARY_PATH=./alt-build ./build/main_origin 
capts@Bob-Standby-PC:~$ echo $?
115
```  
# RPATH behaivor example:
```Bash
capts@Bob-Standby-PC:~$ g++ build/main.o \
> -L../01_constructing_shared_libraries/build \
> -lnumbers \
> -Wl,--disable-new-dtags \
> -Wl,-rpath,'$ORIGIN/../../01_constructing_shared_libraries/build' \
> -o build/main_rpath

capts@Bob-Standby-PC:~$ readelf -d build/main_origin | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN/../../01_constructing_shared_libraries/build]

capts@Bob-Standby-PC:~$ readelf -d build/main_rpath | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000000f (RPATH)              Library rpath: [$ORIGIN/../../01_constructing_shared_libraries/build]

capts@Bob-Standby-PC:~$ LD_LIBRARY_PATH=./alt-build ./build/main_origin
capts@Bob-Standby-PC:~$ echo $?
115

capts@Bob-Standby-PC:~$ LD_LIBRARY_PATH=./alt-build ./build/main_rpath
capts@Bob-Standby-PC:~$ echo $?
15
```