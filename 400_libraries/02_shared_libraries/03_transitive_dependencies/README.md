# Transitive Shared Library Dependencies  
```text
03_transitive_dependencies/
├── README.md
├── build/
│   ├── bin/
│   └── lib/
└── src/
    ├── main.cpp
    ├── square.cpp
    ├── multiply.cpp
    └── numbers.h
```
So far, our executable has depended directly on `libnumbers.so`.  
  
Now we're going to construct a shared library that itself depends on another shared library.  
  
## Direct vs. Transitive dependencies  
```mermaid
flowchart TD
    A["main"]
    B["libnumbers.so"]
    C["liboperations.so"]

    A -->|"Direct dependency"| B
    B -->|"Direct dependency"| C
    A -.->|"Transitive dependency"| C

    classDef executable fill:#2563eb20,stroke:#2563eb
    classDef library fill:#16a34a20,stroke:#16a34a

    class A executable
    class B,C library
```  
From the perspective of `main`:
- `libnumbers.so` is a **direct dependency**.  
- `liboperations.so` is a **transitive dependency**.  
  
From the perspective of `libnumbers.so`, however, `liboperations.so` is a direct dependency.  
  
The distinction depends on which file we'll be examining.  
---
### main.cpp
```C++
#include "numbers.h"

int main()
{
    return square(5);
}
```
---
### square.cpp
```C++
#include "numbers.h"

int square(int a)
{
    return multiply(a, a);
}
```
### multiply.cpp
```C++
#include "numbers.h"

int multiply(int a, int b)
{
    return a * b;
}
```
### numbers.h
```C++
#ifndef NUMBERS_H
#define NUMBERS_H

int square(int a);
int multiply(int a, int b);

#endif
```  
  
## Compiling our object files
```Bash
g++ -fPIC -c src/multiply.cpp -o build/multiply.o
g++ -fPIC -c src/square.cpp   -o build/square.o
g++       -c src/main.cpp     -o build/main.o
```  
  
#### **Inspecting our symbols using `nm`**:
```Bash
nm -C build/main.o build/square.o build/multiply.o
```  
#### **Output:**
```Bash

build/main.o:
                 U square(int)
0000000000000000 T main

build/square.o:
0000000000000000 T square(int)
                 U multiply(int, int)

build/multiply.o:
0000000000000000 T multiply(int, int)
```
```mermaid
flowchart TD
    subgraph MAIN["main.o"]
        M["T main"]
        US["U square(int)"]
    end

    subgraph SQUARE["square.o"]
        TS["T square(int)"]
        UM["U multiply(int, int)"]
    end

    subgraph MULTIPLY["multiply.o"]
        TM["T multiply(int, int)"]
    end

    US -->|"Requires definition"| TS
    UM -->|"Requires definition"| TM

    classDef defined fill:#16a34a20,stroke:#16a34a
    classDef undefined fill:#d9770620,stroke:#d97706

    class M,TS,TM defined
    class US,UM undefined
```
## Constructing our first library
We'll start with the library that has no dependency on our other arithmetic funtions.
```Bash
g++ -shared build/multiply.o \
    -o build/lib/liboperations.so
```  
  
#### **Verify it's dynamic symbols:**
```Bash
nm -DC build/lib/liboperations.so
```
#### **Output:**
```Bash
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```  
  
## A dynamic library's dependency on another library  
When we construct `libnumbers.so`, we want it to contain the definition of `square()` while retaining a dynamic dependency on `multiply()` from `liboperations.so`.  
  
### Constructing a dependent shared library
Previously, we constructed a shared library using `-shared` and linked it to the executable, at build-time, using `-L` and `-l`. We'll link the link the 2 libraries, at build-time, the same way:  
```Bash
g++ -shared build/square.o \
    -Lbuild/lib \
    -loperations \
    -o build/lib/libnumbers.so
```  
  
Let's break that down.  
  
|Component|	Responsibility|
|:-|:-|
|`-shared`|	Produce a shared object instead of an executable|
|`build/square.o`| Object file containing our implementation of `square()`|
|`-Lbuild/lib`|	Directory in which the linker searches for libraries|
|`-loperations`|	Link against `liboperations.so`|
|`-o build/lib/libnumbers.so`|	Name and location of the resulting shared library|  
  
The interesting thing here is that **linking against a shared library isn't restricted to constructing executables**. We can also link against a shared library when constructing another shared library. 
```mermaid
flowchart TD
    A["multiply.cpp"] -->|"g++ -fPIC -c"| B["multiply.o"]
    B -->|"g++ -shared"| C["liboperations.so"]

    D["square.cpp"] -->|"g++ -fPIC -c"| E["square.o"]

    E --> F["Linker"]
    C -->|"-Lbuild/lib -loperations"| F

    F -->|"-shared"| G["libnumbers.so"]
    G -.->|"DT_NEEDED"| C

    classDef object fill:#2563eb20,stroke:#2563eb
    classDef library fill:#16a34a20,stroke:#16a34a
    classDef linker fill:#d9770620,stroke:#d97706

    class B,E object
    class C,G library
    class F linker
```  
  
## Inspecting our new shared library  
Let's use two familiar commands to examine what we've produced.  
---
### **Inspect the dynamic symbol table:**
```Bash
nm -DC build/lib/libnumbers.so
```
#### **Output:**
```Bash
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T square(int)
                 U multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```  
---
### **Inspect the dynamic dependencies:**
```Bash
readelf -d build/lib/libnumbers.so | grep NEEDED
```  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)  Shared library: [liboperations.so]
```  
---
## What would we expect?  
Remember that `square.cpp` contains:
```C++
int square(int a)
{
    return multiply(a, a);
}
```  
  
And `multiply()` is defined in `liboperations.so`.  
  
After constructing `libnumbers.so`, what symbol types would you expect to see for these two functions in its dynamic symbol table?  
  
|**Function**|	**Expected symbol type**|
|:-|:-|
|square(int)|	?|
|multiply(int, int)|	?|  
  
Let's think back to our static library exercises. When we linked against a static library to resolve `multiply()`, its definition was incorporated into the resulting binary.  
  
**Will that same thing happen when we link against a shared library?**  
  
### Inspecting shared libraries with `nm`:
```Bash
nm -DC build/lib/libnumbers.so build/lib/liboperations.so
```
#### **Output:**
```Bash
build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T square(int)
                 U multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```  
  
Let's compare what we'd expect from static and dynamic linking..  
  
|Symbol|	Linking against liboperations.a|	Linking against liboperations.so|
|:-|:-|:-|
|square(int)|	T|	T|
|multiply(int, int)|	T|	U|  
  
Notice the with dynamic linking, `multiply()` remains an undefined symbol within `libnumbers.so`.  
  
## Why does it remain undefined?  
Because the definition of `multiply()` is not incorporated into `libnumbers.so`. It remains inside `liboperation.so`.  
  
```mermaid
flowchart LR
    subgraph NUM["libnumbers.so"]
        A["T square(int)"]
        B["U multiply(int, int)"]
        A -->|"References"| B
    end

    subgraph OPS["liboperations.so"]
        C["T multiply(int, int)"]
    end

    B -.->|"Dynamic symbol resolution"| C

    classDef defined fill:#16a34a20,stroke:#16a34a
    classDef undefined fill:#d9770620,stroke:#d97706

    class A,C defined
    class B undefined
```  
  
This is different from our static library exercises, where the linker extracted `multiply.o` and incorporated its contents into the resulting binary.  
  
## Let's verify this  
  
#### Inspecting libraries
```Bash
nm -DC build/lib/libnumbers.so build/lib/liboperations.so
```
#### **Output:**
```Bash

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T square(int)
                 U multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T multiply(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```  
  
### Inspect the recorded dependency:
```Bash
readelf -d build/lib/libnubers.so | grep NEEDED
```  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)      Shared library: [liboperations.so]
```  
  
We expect to find two important particularly important pieces of information:
- `U multiply(int, int)` in the dynamic symbol table.
- `DT_NEEDED` identifying liboperations.so in the dynamic section  
  
We now have two separate pieces of information stored in `libnumbers.so`:  
  
|**Information**|	**Stored in**|
|:-|:-|
|Undefined symbol `multiply(int, int)`|	Dynamic symbol table (`.dynsym`)|
|Dependency on `liboperations.so`|	Dynamic section (`.dynamic`)|  
  
  The `DT_NEEDED` entry identifies a required shared library, while the undefined symbol identifies a required definition. These are related, but separate pieces of information.  
    
## Our current dependency structure
```mermaid
flowchart TD
    subgraph NUM["libnumbers.so"]
        A[".dynsym"]
        B[".dynamic"]
        A --> C["T square(int)"]
        A --> D["U multiply(int, int)"]
        B --> E["DT_NEEDED: liboperations.so"]
    end

    subgraph OPS["liboperations.so"]
        F[".dynsym"]
        F --> G["T multiply(int, int)"]
    end

    D -.->|"Required symbol definition"| G
    E -->|"Required shared library"| OPS
```  
  
Our next step is to link `main.o` against `libnumbers.so`.  
  
## Introducing `rpath-link`
Before linking the executable, we need to introduce one additional linker option:
```Bash
-Wl,-rpath-link,build/lib
```  
  
When linking our executable against `libnumbers.so`, the linker also needs to locate `liboperations.so`, because it is a dependency of `libnumbers.so`.  
  
The `-rpath-link` option provides a search directory for these indirect shared library dependencies **at link time only**. It does not embed a runtime search path into the executable.  
  
Let's update our understanding of the search-related options.  
  
|Option|	Purpose|	Stage|
|:-|:-|:-|
|-L|	Locate libraries specified using -l|	Link time|
|-l|	Specify a library to link against|	Link time|
|-rpath-link|	Locate indirect shared library dependencies|	Link time
|-rpath|	Embed a runtime search path (also usable by ld during linking)|	Link time / runtime|
|LD_LIBRARY_PATH|	Provide additional library search directories|	Primarily runtime|  
  
```mermaid
flowchart TD
    A["Linker (ld)"]
    A --> B["-Lbuild/lib -lnumbers"]
    A --> C["-rpath-link,build/lib"]

    B --> D["Locate libnumbers.so"]
    D --> E["DT_NEEDED: liboperations.so"]
    E --> F["Locate indirect dependency"]
    C --> F
    F --> G["liboperations.so"]

    D --> H["Produce executable"]
    G --> H

    classDef linker fill:#d9770620,stroke:#d97706
    classDef library fill:#16a34a20,stroke:#16a34a

    class A linker
    class D,G library
```  
  
## Constructing our executables  
We're going to construct two executables, just as we did in our previous RPATH and RUNPATH experiments.  
  
### **Experiment A** -- RPATH
```Bash
g++ build/main.o \
    -Lbuild/lib \
    -lnumbers \
    -Wl,-rpath-link,build/lib \
    -Wl,--disable-new-dtags \
    -Wl,-rpath,'$ORIGIN/../lib' \
    -o build/bin/main_rpath
```  
  
### **Experiment B** -- RUNPATH
```Bash
g++ build/main.o \
    -Lbuild/lib \
    -lnumbers \
    -Wl,-rpath-link,build/lib \
    -Wl,--enable-new-dtags \
    -Wl,-rpath,'$ORIGIN/../lib' \
    -o build/bin/main_runpath
```  
  
> Notice: That we are intentionally not specifying `-loperations` in either command. We want `liboperations.so` to remain an indirect dependency of our executable.  
  
Our directory structure should now look like this:  
```text
build/
├── bin/
│   ├── main_rpath
│   └── main_runpath
├── lib/
│   ├── libnumbers.so
│   └── liboperations.so
├── main.o
├── multiply.o
└── square.o
```  
  
## Inspecting the dependencies  
  
### We'll run:
```Bash
readelf -d build/bin/main_rpath | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```  
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)       Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)       Shared library: [libc.so.6]
 0x000000000000000f (RPATH)        Library rpath: [$ORIGIN/../lib]
```  
  
### Then we run:
```Bash
readelf -d build/bin/main_runpath | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```  
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [libnumbers.so]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN/../lib]
```  
  
We'll also verify that `libnumbers.so` does not have its own embedded runtime search path:  
```Bash
readelf -d build/lib/libnumbers.so | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```  
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)         Shared library: [liboperations.so]
```  
  
> Important: This last check is important because we want to isolate the behavior of the executable's RPATH and RUNPATH.  
  
## Question... ?  
Let's concentrate exclusively on our arithmetic libraries and ignore the system libraries for now.  
  
```mermaid
flowchart TD
    subgraph A["Experiment A"]
        direction TB
        A1["main_rpath<br/>DT_RPATH: $ORIGIN/../lib"]
        A1 --> A2["libnumbers.so"]
        A2 --> A3["liboperations.so"]
    end

    subgraph B["Experiment B"]
        direction TB
        B1["main_runpath<br/>DT_RUNPATH: $ORIGIN/../lib"]
        B1 --> B2["libnumbers.so"]
        B2 --> B3["liboperations.so"]
    end
```  
  
Both shared libraries physically reside in the same directory. Both executables contain identical runtime search paths.  
  
However, `DT_RPATH` can be used to search for transitive dependencies, wheras `DT_RUNPATH` applies only to the object's direct dependencies.  
  
With that in mind, and assuming `LD_LIBRARY_PATH` is unset:  
  
|**Dependency**|**main_rpath**|	**main_runpath**|
|:-|:-|:-|
|Can locate `libnumbers.so`?|	?|	?|
|Can locate `liboperations.so`?|	?|	?|
|Will the executable run?|	?|	?|  
  
Let's construct the executables and inspect the `readelf` outputs first. Then we'll investigate what happens at runtime.  
  
No source code changes are necessary.  
  
## Investigating transitive dependencies  
#### Now that both executables have been constructed, We'll run the following commands:
```Bash
unset LD_LIBRARY_PATH

ldd build/bin/main_rpath
ldd build/bin/main_runpath
```  
  
#### **Output(main_rpath):**
```Bash
    linux-vdso.so.1 (0x00007b73e3318000)
    libnumbers.so => /home/.../build/bin/../lib/libnumbers.so (0x00007b73e3306000)
    libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x00007b73e3000000)
    liboperations.so => /home/.../build/bin/../lib/liboperations.so (0x00007b73e32f6000)
    /lib64/ld-linux-x86-64.so.2 (0x00007b73e331a000)
```  
  
#### **Output(main_runpath):**
```Bash
    linux-vdso.so.1 (0x000074749f2af000)
    libnumbers.so => /home/.../build/bin/../lib/libnumbers.so (0x000074749f29d000)
    libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x000074749f000000)
    /lib64/ld-linux-x86-64.so.2 (0x000074749f2b1000)
    liboperations.so => not found
``` 
  
#### Then we'll attempt to execute both:
```Bash
./build/bin/main_rpath
echo $?

./build/bin/main_runpath
echo $?
```  
  
#### **Output(main_rpath):**
```Bash
25
```  
  
#### **Output(main_runpath):**
```Bash
./build/bin/main_runpath: error while loading shared libraries: liboperations.so: cannot open shared object file: No such file or directory
```  
  
We've now successfully demonstrated the second major behavioral difference between `DT_RPATH` and `DT_RUNPATH`.  
  
This experiment is particularly useful because both shared libraries reside in exactly the same directory, and both executables contain exactly the same search path.  
  
## Analyzing our results 
Let's summarize our actual output.  
  
|**Property**|	**main_rpath**|	**main_runpath**|
|:-|:-|:-|
|Embedded path|	`$ORIGIN/../lib`|	`$ORIGIN/../lib`|
|Direct dependency|	`libnumbers.so`|	`libnumbers.so`|
|Transitive dependency|	`liboperations.so`|	`liboperations.so`|
|`libnumbers.so` located|	Yes|	Yes|
|`liboperations.so` located|	Yes|	No|
|Execution|	Returns 25|	Loading error|  
  
### Why is this happening?  
Let's look at the actual information contained within each of our ELF files, ignoring system libraries.  
  
#### **main_rpath**
```text
DT_NEEDED: libnumbers.so
DT_RPATH:  $ORIGIN/../lib
```  
  
#### **main_runpath**
```text
DT_NEEDED:  libnumbers.so
DT_RUNPATH: $ORIGIN/../lib
```  
  
#### **libnumbers.so**
```text
DT_NEEDED: liboperations.so
```  
  
Notice that `libnumbers.so does not contain an RPATH or a RUNPATH of its own.  
  
When the dynamic loader processes the dependency on `liboperations.so`, it can inherit the executable's RPATH in our first experiment.  
  
However, it cannot inherit the executable's RUNPATH in our second experiment.  
  
**RUNPATH applies to the direct dependencies of the ELF object in which it is defined.**  
  
```mermaid
flowchart TD
    subgraph RP["RPATH - Inherited search path"]
        direction TB
        A["main_rpath<br/>DT_RPATH: $ORIGIN/../lib"]
        B["libnumbers.so"]
        C["liboperations.so"]
        D["Execution succeeds"]

        A -->|"Direct dependency: found"| B
        B -->|"Transitive dependency: found"| C
        A -.->|"Inherited RPATH"| C
        C --> D
    end

    subgraph RUN["RUNPATH - Direct dependencies only"]
        direction TB
        E["main_runpath<br/>DT_RUNPATH: $ORIGIN/../lib"]
        F["libnumbers.so"]
        G["liboperations.so"]
        H["Loading error"]

        E -->|"Direct dependency: found"| F
        F -->|"Transitive dependency: not found"| G
        E -.->|"RUNPATH not inherited"| G
        G --> H
    end

    classDef found fill:#16a34a20,stroke:#16a34a
    classDef missing fill:#dc262620,stroke:#dc2626
    classDef executable fill:#2563eb20,stroke:#2563eb

    class A,E executable
    class B,C,D,F found
    class G,H missing
```  
  
This also demonstrates that **the dynamic loader does not automatically search the directory containing a shared library for that library's dependencies**.  
  
If it did, both of our executables would have succeded, since `libnumbers.so` and `liboperations.so` are sitting right beside each other.  
  
## Giving the shared library its own RUNPATH  
Now that we understand the problem, let's investigate the proper solution without switching back to RPATH.  
  
So far, we've only embedded runtime search paths into executables.  
  
However, we can also embed them into **shared libraries**.  
  
Our objective is to establish the folling arrangement:  
  
```mermaid
flowchart TD
    A["main_runpath<br/>DT_RUNPATH: $ORIGIN/../lib"]
    B["libnumbers.so<br/>DT_RUNPATH: $ORIGIN"]
    C["liboperations.so"]

    A -->|"Direct dependency"| B
    B -->|"Direct dependency"| C

    classDef executable fill:#2563eb20,stroke:#2563eb
    classDef library fill:#16a34a20,stroke:#16a34a

    class A executable
    class B,C library
```  
Each ELF object is responsible for providing a search path for its own direct dependencies.  
  
### Our next experiment  
  
#### We only need to relink `libnumbers.so`:  
```Bash
g++ -shared build/square.o \
 -Lbuild/lib \
 -loperations \
 -Wl,--enable-new-dtags \
 -Wl,-rpath,'$ORIGIN' \
 -o build/lib/libnumbers.so
```

We're intentionally replacing our existing `libnumbers.so`. We don't need to recompile any source files or relink either executable.  
  
#### Inspect the modified library:
```Bash
readelf -d build/lib/libnumbers.so | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
``` 
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)             Shared library: [liboperations.so]
 0x000000000000001d (RUNPATH)            Library runpath: [$ORIGIN]
```  
  
#### Then test our previously failing executable:
```Bash
ldd build/bin/main_runpath

./build/bin/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
:~/$ ldd build/bin/main_runpath
    linux-vdso.so.1 (0x000072e2d0e63000)
    libnumbers.so => /home/.../build/bin/../lib/libnumbers.so (0x000072e2d0e51000)
    libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x000072e2d0c00000)
    liboperations.so => /home/.../build/bin/../lib/liboperations.so (0x000072e2d0e41000)
    /lib64/ld-linux-x86-64.so.2 (0x000072e2d0e65000)

:~/$ ./build/bin/main_runpath
:~/$ echo $?
25
```  
  
## Another look at $ORIGIN  
`$ORIGIN` is not exclusive to executables. When used in an embedded runtime search path, **it expands to the directory containing the ELF object in which it appears**.  
  
**Our current directory structure illustrates this nicely:**  
```text
build/
├── bin/
│   └── main_runpath
└── lib/
    ├── libnumbers.so
    └── liboperations.so
```  
  
|ELF object|	$ORIGIN expands to|	Embedded RUNPATH|
|:-|:-|:-|
|main_runpath|	build/bin/|	$ORIGIN/../lib|
|libnumbers.so|	build/lib/|	$ORIGIN|  
> Notice: Both RUNPATH entries ultimately identify the same directory, but they reach it from different starting points  
  
## Independent runtime search paths  
Here's a diagram worth examining:
```mermaid
flowchart TD
    subgraph BIN["build/bin/"]
        A["main_runpath"]
        B["DT_RUNPATH: $ORIGIN/../lib"]
        A --- B
    end

    subgraph LIB["build/lib/"]
        C["libnumbers.so"]
        D["DT_RUNPATH: $ORIGIN"]
        E["liboperations.so"]
        C --- D
    end

    A -->|"DT_NEEDED: libnumbers.so"| C
    C -->|"DT_NEEDED: liboperations.so"| E

    B -.->|"Search build/bin/../lib"| C
    D -.->|"Search build/lib"| E

    classDef executable fill:#2563eb20,stroke:#2563eb
    classDef library fill:#16a34a20,stroke:#16a34a
    classDef path fill:#d9770620,stroke:#d97706

    class A executable
    class C,E library
    class B,D path
```  
The advantage of this arrangement is that `libnumbers.so` provides its own runtime search path rather than relying on one inherited from the executable.  
  
## Verifying our solution  

#### After relinking `libnumbers.so` with its own RUNPATH, we'll run:  
```Bash
readelf -d build/lib/libnumbers.so | grep -E 'NEEDED|RPATH|RUNPATH|ORIGIN'
```  
  
#### **Output:**
```Bash
 0x0000000000000001 (NEEDED)       Shared library: [liboperations.so]
 0x000000000000001d (RUNPATH)      Library runpath: [$ORIGIN]
```  
  
#### Then:
```Bash
unset LD_LIBRARY_PATH

ldd build/bin/main_runpath

./build/bin/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
:~$ unset LD_LIBRARY_PATH
:~$ ldd build/bin/main_runpath

linux-vdso.so.1 (0x0000745b48b91000)
libnumbers.so => /home/.../build/bin/../lib/libnumbers.so (0x0000745b48b7f000)
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000745b48800000)
liboperations.so => /home/.../build/bin/../lib/liboperations.so (0x0000745b48b6f000)
/lib64/ld-linux-x86-64.so.2 (0x0000745b48b93000)

:~$ ./build/bin/main_runpath
:~$ echo $?
25
```  
> **Notice:** Pay particular attention to the fact that we haven't relinked the executable. We've only relinked one of its shared library dependencies.  
  
That is another fundamental difference between static and shared libraries, and something we should explore further, now that we've verified the results.  
  
Let us reveiw what we've accomplished here:  
  
|**File**|**Recompiled?**|**Relinked?**|
|:-|:-|:-|
|`main_runpath`|	No|	No|
|`main.o`|	No|	No|
|`square.o`|	No|	No|
|`multiply.o`|	No|	No|
|`liboperations.so`|	No|	No|
|`libnumbers.so`|	No|	Yes|  
  
We fixed the executable's runtime loading problem without modifying the executable itself.  
  
This leads us into another interesting characteristic of shared libraries.  
  
# Replacing shared libraries
One of the practical advantages of shared libraries is that their implementations can be updated independently of the executables that use them, provided that binary compatibility is maintained.  
  
We can demonstrate this ourselves.  
  
## Our current implementation  
Remember our 3 source files:  
  
#### **main.cpp**
```C++
int main()
{
    return square(5);
}
```  
  
#### **square.cpp**
```C++
int square(int a)
{
    return multiply(a, a);
}
```
  
#### **multiply.cpp** 
```C++
int multiply(int a, int b)
{
    return a * b;
}
```  
  
Our current execution path looks like this:
```mermaid
flowchart TD
    subgraph EXE["main_runpath"]
        A["main()"]
    end

    subgraph NUM["libnumbers.so"]
        B["square(5)"]
    end

    subgraph OPS["liboperations.so"]
        C["multiply(5, 5)"]
    end

    A --> B
    B --> C
    C -->|"Returns 25"| B
    B -->|"Returns 25"| A
```  
  
## Establishing a basline  
Befor changing anything, let's record the SHA-256 hashes of our three linked ELF files.  
```Bash
sha256sum \
build/bin/main_runpath \
build/lib/libnumbers.so \
build/lib/liboperations.so \
> build/before.sha256
```  
  
#### Inspect the recorded hashes:
```Bash
cat build/before.sha256
```  
  
#### **Output:**
```Bash
89131c9fb0d0de12bdf7a7d0c50f07664e785554aab593178b8c52a174d99412  build/bin/main_runpath
112062430c6f80a190edaec4c91a249ae08865ffad2f72092e7c902327cfe2e4  build/lib/libnumbers.so
8c8817e590d0c8c224219e38f563dc83de699843bfd0436e18fed1649545351d  build/lib/liboperations.so
```  
  
We'll use these later to prove which files have changed.
  
> **We'll also commit to git right here: `git commit -m "build/before.sha256"`
  
## Modifying a shared library implementation  
Changing only `multiply.cpp`:  
  
#### **multiply.cpp**
```C++
#include "numbers.h"

int multiply(int a, int b)
{
    return a * b + 10;
}
```  
  
Obviously, this is no longer a mathematically correct implementation of multiplication. We're deliberately changing its behavior for demonstration purposes while preserving its function signature.  

#### Recompiling its object file:  
```Bash
g++ -fPIC -c src/multiply.cpp -o build/multiply.o
```  

#### Relinking its shared library:
```Bash
g++ -shared build/multiply.o \
    -o build/lib/liboperations.so
```  
  
**We will not recompile or relink anything else.**    
  
Our build operation should look like this:  
```mermaid
flowchart TD
    A["Modified multiply.cpp"]
    A -->|"g++ -fPIC -c"| B["New multiply.o"]
    B -->|"g++ -shared"| C["New liboperations.so"]

    D["Existing main_runpath"]
    E["Existing libnumbers.so"]

    D -->|"Unchanged dependency"| E
    E -->|"Unchanged dependency"| C

    classDef changed fill:#d9770620,stroke:#d97706
    classDef unchanged fill:#16a34a20,stroke:#16a34a

    class A,B,C changed
    class D,E unchanged
```  
  
## Prediction question... 
*This is an investigatory question, not a review question. We'll keep the question in mind as we move forward.*  
  
Having replace only `liboperations.so`, what do we expect will happen when we execute:
```Bash
./build/bin/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
Which do we expect:
- `25` -- the original behavior?
- `35` -- the modified behavior?
- A loading or symbol resolution error.  
```
   
#### After running the executable, we can check our original hashes:  
```Bash
sha256sum -c build/before.sha256
```  
  
#### **Output:**
```Bash
build/bin/main_runpath: OK
build/lib/libnumbers.so: OK
build/lib/liboperations.so: FAILED
sha256sum: WARNING: 1 computed checksum did NOT match
```  
  
This will give us direct evidence of which binaries have changed and which have remained untouched.  
  
> **Important:** This experiment helps us establish a practical reason for using shared libraries rather than static libraries, beyond simply understanding the mechanics of dynamic linking.  
  
#### **Checksum Output:**
```Bash
build/bin/main_runpath: OK
build/lib/libnumbers.so: OK
build/lib/liboperations.so: FAILED
sha256sum: WARNING: 1 computed checksum did NOT match
```  
This is good and exactly what we wanted to establish with checksums.  
  
The `FAILED` message is expected in this case. It simply indicates that the current contents of `liboperations.so` no longer matches its original SHA-256 hash.  
  
|File|	Checksum|	Contents|
|:-|:-|:-|
|main_runpath|	OK|	Unchanged|
|libnumbers.so|	OK|	Unchanged|
|liboperations.so|	FAILED|	Modified|  
  
We've independently verified that neither the executable nor the intermediate shared library has been modified.  
  
## Comparing the execution behavior  
Now let's see whether changing only `liboperations.so` has changed the behavior of our executable.  
  
```Bash
./build/bin/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
35
```  
  
Remember, we changed the implementation of multiply() from:  
```C++
return a * b:
```  
  
To:
```C++
return a * b + 10;
```  
  
This diagram illustrates what we've done:
```mermaid
flowchart TD
    subgraph BEFORE["Before library replacement"]
        direction TB
        A["main_runpath"] --> B["libnumbers.so"]
        B --> C["liboperations.so"]
        C --> D["5 * 5 = 25"]
    end

    subgraph AFTER["After library replacement"]
        direction TB
        E["main_runpath"] --> F["libnumbers.so"]
        F --> G["Modified liboperations.so"]
        G --> H["5 * 5 + 10 = 35"]
    end

    A -.-|"Identical checksum"| E
    B -.-|"Identical checksum"| F
    C -.-|"Different checksum"| G

    classDef unchanged fill:#16a34a20,stroke:#16a34a
    classDef changed fill:#d9770620,stroke:#d97706

    class A,B,E,F unchanged
    class G,H changed
```  
  
## Why this matters  
Imagine that instead of one executable, we had 100 different executables that depended on `liboperations.so`.  
  
We could potentially update the behavior of all 100 programs by replacing that single shared library, without recompiling or relinking any of those executables.  
  
That's one of the fundamental practical advantages of shared libraries.  
  
However, there is an important condition: **the replacement library must remain binary-compatible with its consumers.**  
  
That brings us toward two concepts we'll eventually need to understand:  
  
|**Term**| **Meaning**|
|:-|:-|
|API|	Application Programming Interface|
|ABI|	Application Binary Interface|
|||  
We won't get into this quite yet.  
  
For now, We'll just be content in knowing that our executalbe returns `35`. The value returned from our modified `liboperations.so`.  
  
We've now demonstrated one of the fundemental advantages of shared libraries: **We can change a program's behavior without rebuilding the program itself.**  
  
Our checksums and exit statuses provide evidence of exactly that.  
  
|**File**|	**Contents changed?**|
|:-|:-|
|main_runpath|	No|
|libnumbers.so|	No|
|liboperations.so|	Yes|
|Program exit status|	25 → 35|
|||  
However, we've been careful to change only the implementation of `multiply()`, not it's function signature.  
  
Let's investigate why that matters.  
  
## Changing the function signature  
So far, we've preserved this signature:
```C++
int multiply(int a, int b);
```  
  
We've changed what the function does, but not how other compiled code references it.  
  
#### Before changing anything else, we'll examin the mangled symbol names in our two libraries:  
```Bash
nm -D build/lib/libnumbers.so build/lib/liboperations.so
```  
  
#### **Output:**
```Bash

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T _Z6squarei
                 U _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__
```  
  
Remember that these are the actual symbol names used for symbol resolution, rather than the human-readable names produced through demangling(`-C`).  

## Breaking binary compatibility  
  
#### Let's deliberately change the parameter types in multiply.cpp: 
```C++
#include "numbers.h"

int multiply(long a, long b)
{
    return a * b + 10;
}
```  
  
**We'll leave `numbers.h`, `square.cpp`, and `main.cpp` unchanged.** We want to simulate replacing a library with an incompatible implementation while leaving its existing consumers untouched.  
  
#### We'll recompile and relink **ONLY** `liboperations.so`:
```Bash
g++ -fPIC -c src/multiply.cpp -o build/multiply.o

g++ -shared build/multiply.o -o build/lib/liboperations.so
```

#### Now we'll inspect the two libraries again, using `nm`:
```Bash
nm -D build/lib/libnumbers.so build/lib/liboperations.so
```  
  
#### **Output:**
```Bash

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T _Z6squarei
                 U _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__
```
  
## An investigatory exercise
Our dependency structure hasn't changed.
```mermaid
flowchart TD
    A["main_runpath<br/>Unchanged"]
    B["libnumbers.so<br/>Unchanged"]
    C["liboperations.so<br/>Modified function signature"]

    A -->|"DT_NEEDED"| B
    B -->|"DT_NEEDED"| C

    classDef unchanged fill:#16a34a20,stroke:#16a34a
    classDef modified fill:#d9770620,stroke:#d97706

    class A,B unchanged
    class C modified
```  
  
Both shared libraries still exist, their filenames haven't changed, and our embedded runtime search paths are still valid.  
  
#### Let's investigate three things:
```Bash
# Inspect the symbol names
nm -D build/lib/libnumbers.so build/lib/liboperations.so

# Inspect library locations
ldd build/bin/main_runpath

# Execute the program
./build/bin/main_runpath
echo $?
```  
  
**What we're investigating:**
- Whether the mangled symbol name changes. 
- Whether the dynamic loader can still locate both libraries.
- Whether locating a library is sufficient for successful program execution.  
  
This exercise will give us a practical introduction to the **ABI(Application Binary Interface)** without getting buried in its theoretical details.  
  
#### **Output:**
```Bash
~:$ nm -D build/lib/libnumbers.so build/lib/liboperations.so

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T _Z6squarei
                 U _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

~:$ ldd build/bin/main_runpath

        linux-vdso.so.1 (0x0000706d4859e000)
        libnumbers.so => /home/.../build/bin/../lib/libnumbers.so (0x0000706d4858c000)
        libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x0000706d48200000)
        liboperations.so => /home/.../build/bin/../lib/liboperations.so (0x0000706d4857c000)
        /lib64/ld-linux-x86-64.so.2 (0x0000706d485a0000)

~:$ ./build/bin/main_runpath

~:$ echo $?
35
```  
  
> **Mistake:** Something's not right here. There is a mistake. Let's take a look at how we read mangled function names...  
  
|**Component**|	**Meaning**|
|:-|:-|
|_Z|	Mangled name prefix|
|8	|Length of the identifier|
|multiply|	Function name|
|i|	First parameter is int|
|i|	Second parameter is int|  
|||  
  
  These are the codes for common fundamental C++ types.
|**Code**|	**C++ type**|
|:-|:-|
|v|	`void`|
|b|	`bool`|
|c|	`char`|
|a|	`signed char`|
|h|	`unsigned char`|
|w|	`wchar_t`|
|s|	`short`|
|t|	`unsigned short`|
|i|	`int`|
|j|	`unsigned int`|
|l|	`long`|
|m|	`unsigned long`|
|x|	`long long`|
|y| `unsigned long long`|
|f|	`float`|
|d|	`double`|
|e|	`long double`|
|z|	`Ellipsis (...)`|
  
We can see that in `liboperations.so` that the function still takes (int,int) as its two parameters. It was supposed to be changed to (long,long). Let's change it and recompile.  
  
#### After making the correct changes(actual copy of source code):
```C++
#include "numbers.h"

int multiply(long a, long b)
{
    return a * b + 10;
}
```  
  
#### Then we recompile:
```Bash
g++ -fPIC -c src/multiply.cpp -o build/multiply.o

g++ -shared build/multiply.o -o build/lib/liboperations.so
```  
  
#### Then inspect, again:
```Bash
nm -D build/lib/libnumbers.so build/liboperations.so
```  
  
#### **Output:**
```Bash

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T _Z6squarei
                 U _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T _Z8multiplyll
                 w __cxa_finalize
                 w __gmon_start__
```  
  
This looks more like what we are attempting to demonstrate. Now we see `_Z8multiplyii` and `_Z8multiplyll`.  
  
#### Let's try to run again:
```Bash
./build/bin/main_runpath
echo $?
```  
  
#### **Output:**
```Bash
./build/bin/main_runpath: symbol lookup error: /home/capts/notes/make/compilation_with_make/400_libraries/02_shared_libraries/03_transitive_dependencies/build/bin/../lib/libnumbers.so: undefined symbol: _Z8multiplyii
```  
  
> **Notice:** That we recieve a **symbol lookup error**, rather than a library loading error.
>> That's an important distinction.  
  
## Analyzing the symbol lookup failure. 
Looking back at our symbol table entries. 
```text
build/lib/libnumbers.so:
                 U _Z8multiplyii

build/lib/liboperations.so:
00000000000010f9 T _Z8multiplyll
```  
  
After demangling:  
  
|**Library**|	**Type**|	**Symbol**|
|:-|:-|:-|
|`libnumbers.so`|	`U`|	`multiply(int, int)`|
|`liboperations.so`|	`T`|	`multiply(long, long)`|  
||||  
The dynamic loader can locate both shared libraries, but it cannot find the required symbol definition.  
  
The loader doesn't perform C++ overload resolution or implicit type conversions. Those are responsibilities of the compiler.  
  
From the dynamic loader's perspective, `_Z8multiplyii` and `_Z8multiplyll` are two entirely different symbol names.  
  
```mermaid
flowchart TD
    A["main_runpath"] -->|"DT_NEEDED"| B["libnumbers.so"]
    B -->|"DT_NEEDED"| C["liboperations.so"]

    B --> D["Required: _Z8multiplyii"]
    C --> E["Provided: _Z8multiplyll"]

    D --> F{"Matching symbol?"}
    E --> F

    F -->|"No"| G["Symbol lookup error"]

    classDef library fill:#16a34a20,stroke:#16a34a
    classDef required fill:#d9770620,stroke:#d97706
    classDef failure fill:#dc262620,stroke:#dc2626

    class A,B,C library
    class D required
    class F,G failure
```  
  
## Library searching vs. symbol resolution
We've now encountered two different categories of runtime errors throughout our shared library exercises.  
  
|**Error**|	**Cause**|
|:-|:-|
|cannot open shared object file|	The required shared library cannot be located or opened.|
|undefined symbol|	The required symbol definition cannot be resolved.|
|||  
These are two distinct responsibilities of the dynamic loader.  
  
```mermaid  
flowchart TD
    A["Executable"] --> B["Read dynamic dependencies"]
    B --> C["Search for required libraries"]
    C --> D{"Libraries located?"}

    D -->|"No"| E["Library loading error"]
    D -->|"Yes"| F["Load libraries"]

    F --> G["Resolve required symbols"]
    G --> H{"Symbol definition available?"}

    H -->|"No"| I["Symbol lookup error"]
    H -->|"Yes"| J["Successful execution"]

    classDef failure fill:#dc262620,stroke:#dc2626
    classDef success fill:#16a34a20,stroke:#16a34a

    class E,I failure
    class J success
```  
> This is a simplified conceptual diagram. Symbol resolution can also occur during program execution rather than entirely at startup, something we'll explore when we learn about **lazy binding**.  
  
## Restoring binary compatibility  
Now we'll demonstrate something interesting.  
  
Instead of removing our new `long` implementation, let's provide **both implementations** inside `liboperations.so`.  
  
#### **Let's Modify `multiply.cpp`**(actual copy):
```C++
#include "numbers.h"

int multiply(int a, int b)
{
    return a * b;
}

int multiply(long a, long b)
{
    return a * b + 10;
}
```  
  
#### Recompile and relink only `liboperations.so`:
```Bash
g++ -fPIC -c src/multiply.cpp -o build/multiply.o

g++ -shared build/multiply.o -o build/lib/liboperations.so
```  
  
#### Inspect the symbols:
```Bash
nm -D build/lib/libnumbers.so build/lib/liboperations.so
```  
  
#### **Output:**
```Bash

build/lib/libnumbers.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
0000000000001119 T _Z6squarei
                 U _Z8multiplyii
                 w __cxa_finalize
                 w __gmon_start__

build/lib/liboperations.so:
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T _Z8multiplyii
0000000000001113 T _Z8multiplyll
                 w __cxa_finalize
                 w __gmon_start__
```  
  
As we can see, we now have both:
```text
T _Z8multiplyii
T _Z8multiplyll
```  
  
## Prediction question
This question builds upon what we've already established.  
  
Without recompiling or relinking `main_runpath` or `libnumbers.so`, what do we expect to happen when we run:
```Bash
./build/bin/main_runpath
echo $?
```  
  
#### **Output: ??**
```text
- Return 25?
- Return 35?
- Produce another symbol lookup error?
```  
  
More importantly, **does the order in which we define these two overloaded functions in `multiply.cpp` matter to the dynamic loader?**  
  
We're beginning to explore how a shared library can evolve by providing new functionality while preserving compatibility with it's existing consumers.  
  
> Answer: With the implementation of multiply.cpp changed back to the original/conventional implementation
>> #include "numbers.h"
>>
>>int multiply(int a, int b)  
>>{  
>>    return a * b;  
>>}  
>>
>>int multiply(long a, long b)  
>>{  
>>    return a * b + 10;  
>>}  
>>>**the function multiply(int,int) will return `25`**  
  
## How the symbol is selected  
  
#### Let's look at our actual symbol table entries:
```text
libnumbers.so:
                 U _Z8multiplyii

liboperations.so:
00000000000010f9 T _Z8multiplyii
0000000000001113 T _Z8multiplyll
```  
  
The dynamic loader doesn't need to choose between two overloaded funtions in the C++ sense. The compiler already made that decision when we originally compiled `square.cpp`.  
  
The dynamic loader simply needs to locate the matching symbol name.  
```mermaid
flowchart TD
    subgraph NUM["libnumbers.so"]
        A["square(int)"]
        B["U _Z8multiplyii"]
        A --> B
    end

    subgraph OPS["liboperations.so"]
        C["T _Z8multiplyii<br/>multiply(int, int)"]
        D["T _Z8multiplyll<br/>multiply(long, long)"]
    end

    B -->|"Matching symbol"| C
    B -.->|"Different symbol"| D

    C --> E["Symbol resolution succeeds"]
    D --> F["Not required by this caller"]

    classDef required fill:#d9770620,stroke:#d97706
    classDef resolved fill:#16a34a20,stroke:#16a34a
    classDef unused fill:#64748b15,stroke:#64748b,stroke-dasharray:5 5

    class B required
    class C,E resolved
    class D,F unused
```  
  
## What we've learned about binary compatibility  
We've now demonstrated three differnt ways of modifying a shared library.  
  
|**Modification**|**Symbol name changes?**|**Binary compatibility**|
|:-|:-|:-|
|Change a function's implementation|	No	|Preserved in our example|
|Replace a function's parameter types|	Yes|	Broken|
|Add an overload while retaining the original|	New symbol added|	Preserved|  
||||
In all three experiments, we left `main_runpath` and `libnumbers.so` untouched.  
  
This gives us some practical insight into how library developers can introduce new functionality without breaking existing applications.  
  
## An interesting case to investigate next  
Remember when we were discussing name mangling, and we mentioned that ordinary non-template functions don't encode their return types into their mangled names?  
  
Consider these two function definitions, compiled independently:
```C++
int multiply(int a, int b)
{
    return a * b;
}
```  
  
```C++
double multiply(int a, int b)
{
    return a * b;
}
```  
  
Both produce:  
```text
_Z8multiplyii
```  
  
However, on your x86-64 Linux system, an int and a double are returned using different CPU registers.  
  
|**Return type**|**Return register**|
|:-             |:-                 |
|`int`          |`EAX`              |
|`long`         |`RAX`              |
|`float`        |`XMM0 `            |
|`double`       |`XMM0`             |
|               |                   |  
This introduces an interesting situation:  
  
**What happens when the dynamic loader successfully resolves a symbol, but the caller and the implementation disagree about how that function returns its value?**  
  
*This is an investigatory question -- new material, not a review question*  
  
I think this  would make a particularly worthwhile experiment becasue it will demonstrate that binary compatibility involves considerably more than just matching symbol names.  
  
## Breaking the ABI without changing the symbol name  
This experiment is a little different from our previous one.  
  
Previously, we changes the parameter types of `multiply()`, which changed its *mangled name* and caused a *symbol lookup error*.  
  
This time, we're going to change **only the return type**, leaving the mangled name intact.  
  
### 1. Create an incompatible implementation  
We'll remain in:
```Bash
02_shared_libraries/03_transitive_dependencies/
```  
  
Let's create a separate source file so that we can preserve our working implementation.  

### **src/multiply_abi_mismatch.cpp**(actual copy)
```C++
double multiply(int a, int b)
{
    return a * b + 10.0;
}
```  
**Notice that we've deliberately omitted:
```C++
#include "numbers.h"
```  
  
That's because `numbers.h` still declares `multiply()` as return `int`. Including it would cause a compilation error due to the conflicting return types.  
  
> **Context:** We're intentionally creating a situation where the compiler compiling the library sees a different return type than the compiler that originally compiled its consumer.  
  
### 2. Compile and inpect  
```Bash 
g++ -fPIC -c src/multiply_abi_mismatch.cpp -o build/multiply_abi_mismatch.o
```  
  
### Inspect the new object file:  
```Bash
nm build/multiply_abi_mismatch.o
```
  
#### **Output:**
```Bash
0000000000000000 T _Z8multiplyii
```  
  
Notice that the return type has changed, but the mangled name hasn't.  
  
### 3. Replace the shared library  
```Bash
g++ -shared build/multiply_abi_mismatch.o \
-o build/lib/liboperations.so
```  
  
### Now we inspect both libraries
```Bash
nm -D build/lib/libnumbers.so build/lib/liboperations.so
```  
  
#### **Output**(stripped)**:**
```Bash
build/lib/libnumbers.so:
                 U _Z8multiplyii

build/lib/liboperations.so:
00000000000010f9 T _Z8multiplyii
```  
  
As far as symbol names are concerned, everything appears compatible.  
  
### 4. Where the problem occurs  
On our x86-64 Linux system, the calling convention specifies different registers for different return types.  
  
|**Return type**|	**CPU register**|
|`int`          |	`EAX`           |
|`double`       |	`XMM0`          |
|               |                   |  
Our existing `libnumbers.so` was compiled expecting an `int` to be returned from `multiply()`. Consequently, it expects to retrieve the result from `EAX`.  
  
Our new implementation returns a `double` through `XMM0`.  
```mermaid
flowchart TD
    subgraph CALLER["libnumbers.so"]
        A["square(5)"]
        B["Call _Z8multiplyii"]
        C["Retrieve result from EAX"]
        A --> B
    end

    subgraph CALLEE["liboperations.so"]
        D["multiply(int, int)"]
        E["Calculate 35.0"]
        F["Return result through XMM0"]
        D --> E --> F
    end

    B -->|"Symbol resolution succeeds"| D
    F -->|"Return control to caller"| C
    C --> G["Incorrect or unintended result"]

    classDef success fill:#16a34a20,stroke:#16a34a
    classDef mismatch fill:#dc262620,stroke:#dc2626

    class B,D success
    class C,F,G mismatch
```