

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
---
### 6. Build-time environment variables
These are named values supplied to build tools through their process environment. The program listed under Read by interprets the variable during the build. The effect can extend beyond building: for example, GNU `ld` can use `LD_RUN_PATH` to record a search path that will later be used at runtime.
|Variable|	Read by|	What it does|
|:-|:-|:-|
|`LIBRARY_PATH`|	GCC driver|	Supplies additional library search directories during linking.|
|`LD_RUN_PATH`|	GNU ld|	Supplies a runtime search path to embed when no explicit -rpath option is provided.|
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
---
### 8. Dynamic string tokens
These are placeholders that the dynamic linker expands in supported strings, including certain embedded search paths and environment-variable values. Preserve the literal token when passing it through the shell—for example, `'$ORIGIN/lib'`—so the loader can expand it later. $ORIGIN refers to the relevant executable or shared object’s directory, rather than the current working directory.
|Token|	Alternative syntax|	What it expands to|
|:-|:-|:-|
|$ORIGIN|	`${ORIGIN}`|	Directory containing the relevant executable or shared object.|
|$LIB|	`${LIB}`|	Architecture- and system-dependent library directory name.|
|$PLATFORM|	`${PLATFORM}`|	Platform string supplied to the dynamic loader, when available.|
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
---
### 10. Comparing embedded runtime search paths: DT_RPATH and DT_RUNPATH
Both entries specify runtime library search directories, but their precedence and treatment of indirect dependencies differ. This comparison describes ordinary glibc/Linux loading for dependency names without a slash. An object’s DT_RPATH is ignored when that object also contains DT_RUNPATH.
|Behavior|	DT_RPATH|	DT_RUNPATH|
|:-|:-|:-|
|Status|	Legacy|	Modern|
|Precedence over `LD_LIBRARY_PATH`|	Yes, when applicable|	No|
|Applies to indirect dependencies|	Can|	No|
|Recommended for new builds|	Generally no|	Yes|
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