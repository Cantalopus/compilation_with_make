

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
|Program|Responsibility|
|:-|:-|
|`ld`	|Link editor — performs linking at build time.|
|`ld.so`	|Dynamic linker/loader — loads shared libraries and performs dynamic linking at runtime.|
|`g++`	|Compiler driver — coordinates the compilation process, including invoking the build-time linker.|

### Compiletime Flags
|Option|Meaning|What it does|
|:-|:-|:-|
| `-c` |Compile without linking |Produces a relocatable object file when given C/C++ source.
|`-fPIC`	|Position Independent Code|Generates position-independent code suitable for shared libraries.|
|`-fpic`	|Position Independent Code|Generates position-independent code suitable for shared libraries.|
|`-fPIE`	|Position Independent Executable|Generates position-independent code intended for executables.|
|`-fpie`	|Position Independent Executable|Similar to -fPIE, with potential target-specific differences.|
|`-fvisibility=hidden`	|Symbol visibility|Makes symbols hidden by default, allowing explicit control over which symbols a library exports.|


|Compiler| driver| link options|
|:-|:-|:-|
|`Option`|	Meaning|	What it does|
|`-shared`|	Shared object|	Produces a shared library.|
|`-L`<`path`>|	Library search directory|	Adds a build-time library search directory.|
|`-l`<`name`>|	Library|	Requests linking against lib<name>.so or lib<name>.a, normally preferring the shared library within a searched directory.|
|`-static`|	Static linking|	Prevents linking against shared libraries.|
|`-pie`	|Position-independent executable|	Produces a position-independent executable.|
|`-no-pie`|	Non-PIE executable|	Prevents producing a position-independent executable.|
|`-rdynamic`|	Export dynamic symbols|	Makes additional executable symbols available in the dynamic symbol table.|
|`-Wl,`<`options`>|	Forward to linker|	Passes comma-separated arguments directly to the linker.|
|`-Xlinker` <`option`>|	Forward to linker|	Passes an individual argument directly to the linker.|


|Linker option| What it does|
|:-|:-|
|-rpath=<path>|	Records a runtime library search directory in the output ELF file.|
|-rpath-link=<path>|	Helps locate indirect shared library dependencies during linking, without recording the path for runtime use.|
|-soname=<name>|	Sets the shared library's internal dependency name.|
|--enable-new-dtags|	Uses newer dynamic tags, such as DT_RUNPATH.|
|--disable-new-dtags|	Uses legacy dynamic tags, such as DT_RPATH.|
|--as-needed|	Records shared library dependencies only when they satisfy the linker's requirements at that point in the link.|
|--no-as-needed|	Disables the above filtering of shared library dependencies.|
|-Bstatic|	Selects static libraries for subsequent -l options.|
|-Bdynamic|	Restores dynamic library selection for subsequent -l options.|
|-z defs|	Reports unresolved references from regular object files, even when constructing a shared library.|


|Dynamic tag|	Meaning|	What it describes|
|:-|:-|:-|
|DT_NEEDED	|Needed library|	A direct shared library dependency.|
|DT_SONAME	|Shared Object Name|	The internal dependency name of a shared library.|
|DT_RPATH	|Runtime search path|	Legacy embedded library search directories.|
|DT_RUNPATH	|Runtime search path|	Newer embedded library search directories.|
|DT_FLAGS	|Dynamic flags|	Flags controlling certain dynamic linking behaviors.|
|DT_FLAGS_1	|Additional dynamic flags|	Additional properties and dynamic linking behavior flags.|
|DT_STRTAB	|String table|	Location of the dynamic string table.|
|DT_SYMTAB	|Symbol table|	Location of the dynamic symbol table.|
|DT_STRSZ	|String table| size	Size of the dynamic string table.|
|DT_SYMENT	|Symbol entry size|	Size of an individual symbol table entry.|
|DT_NULL	|Null entry|	Marks the end of the dynamic array.|


# Build-time environment variables
|Variable|	Read by|	What it does|
|:-|:-|:-|
|LIBRARY_PATH|	GCC driver|	Supplies additional library search directories during linking.|
|LD_RUN_PATH|	GNU ld|	Supplies a runtime search path to embed when no explicit -rpath option is provided.|


# Runtime environment variables
|Variable|	Read by|	What it does|
|:-|:-|:-|
|LD_LIBRARY_PATH|	Dynamic linker|	Supplies additional runtime library search directories.|
|LD_PRELOAD|	Dynamic linker|	Requests that specified shared objects be loaded before ordinary dependencies.|
|LD_BIND_NOW|	Dynamic linker|	Forces eager symbol binding instead of lazy binding.|
|LD_DEBUG|	Dynamic linker|	Enables diagnostic output about dynamic linking operations.|
|LD_DEBUG_OUTPUT|	Dynamic linker|	Redirects dynamic linking diagnostics to files.|
|LD_AUDIT|	Dynamic linker|	Loads shared objects that monitor dynamic linking events.|

# Dynamic string tokens
|Token|	Alternative syntax|	What it expands to|
|:-|:-|:-|
|$ORIGIN|	${ORIGIN}|	Directory containing the relevant executable or shared object.|
|$LIB|	${LIB}|	Architecture- and system-dependent library directory name.|
|$PLATFORM|	${PLATFORM}|	Platform string supplied to the dynamic loader, when available.|

|Mechanism|	Category|	Stage|	Purpose|
|:-|:-|:-|:-|
|`-fPIC`|	Compiler option|	Compilation|	How to generate code|
|`-shared`|	Link option|	Linking|	What kind of file to produce|
|`-L`|	Link option|	Linking|	Where to find libraries|
|`-l`|	Link option|	Linking|	Which library to link against|
|`LIBRARY_PATH`|	Environment variable|	Linking	Additional library search directories|
|`-Wl,`|	Driver option|	Linking|	How to forward linker arguments|
|`-rpath`|	Linker option|	Linking|	Record a runtime search path|
|`-soname`|	Linker option|	Linking|	Assign an internal library name|
|`DT_NEEDED`|	Dynamic tag|	Written at link time|	Which library is required|
|`DT_SONAME`|	Dynamic tag|	Written at link time|	Library's internal name|
|`DT_RPATH`|	Dynamic tag|	Written at link time|	Legacy runtime search path|
|`DT_RUNPATH`|	Dynamic tag|	Written at link time|	Modern runtime search path|
|`LD_LIBRARY_PATH`|	Environment variable|	Runtime|	Additional runtime search directories|
|`LD_PRELOAD`|	Environment variable|	Runtime|	Additional libraries to load early|
|`$ORIGIN`|	Dynamic string token|	Runtime expansion|	Object's containing directory|
|`$LIB`|	Dynamic string token|	Runtime expansion|	System-dependent library directory name|
|`$PLATFORM`|	Dynamic string token|	Runtime expansion|	Platform identifier|

|Behavior|	DT_RPATH|	DT_RUNPATH|
|:-|:-|:-|
|Status|	Legacy|	Modern|
|Precedence over| LD_LIBRARY_PATH	Yes, when applicable|	No|
|Applies to indirect dependencies|	Can|	No|
|Recommended for new builds|	Generally no|	Yes|


|Command|	What it allows us to inspect|
|:-|:-|
|`file` \<`exe`\>|	Type of binary file.|
|`readelf` `-h` \<`exe`\>|	ELF header.|
|`readelf` `-S` \<`exe`\>|	ELF section headers.|
|`readelf` `-l` \<`exe`\>|	ELF program headers.|
|`readelf` `-d` \<`exe`\>|	ELF dynamic section.|
|`readelf` `-r` \<`exe`\>|	Relocation entries.|
|`readelf` `--dyn-syms` \<`exe`\>|	Dynamic symbol table.|
|`objdump` `-p` \<`exe`\>|	Binary-specific information, including dynamic entries.|
|`nm` `-DC` lib\<`name`\>.so|	Demangled dynamic symbols.|
|`ldd `\<`exe`\>|	Shared library dependency resolution.|
|`LD_DEBUG=libs` ./\<`exe`\>|	Actual runtime library search operations.|
|`LD_DEBUG=bindings` ./\<`exe`\>|	Runtime symbol binding operations.|
|`g++` `-###` ...|	Commands the compiler driver would invoke without executing them.|






|`-shared`	|Option Flag|creates creates .so file|
|`-L`\<`path`\>	|Option Flag|Linker's library search paths|
|`-l`\<`NAME`\>	|Option Flag|Link against a library lib`NAME`.so or lib`NAME`.a|  
|`-l`\<`NAME`\>	|Option Flag|Link against a library lib`NAME`.so or lib`NAME`.a|  
|`-Wl,`	|Option Flag|Pass argument to the linker|  
|`-rpath`	|Option Flag|Embed a runtime library search path|  
### Runtime Variables
|Mechanism|What it does|
|:-|:-|
|`DT_NEEDED`	|builds shared library out of object files|
|`LD_LIBRARY_PATH`|Path provided to linker at runtime|
  
### Dynamic String Tokens
|Mechanism|What it does|
|:-|:-|
|`$ORIGIN`||Directory containing the executable or shared object| 
|`$LIB`|Architecture-dependent library directory name| 
|`$PLATFORM`|Processor platform string, such as x86_64| 
  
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