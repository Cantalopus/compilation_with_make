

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
### Compiletime Flags
|Mechanism|Type|What it does|
|:-|:-|:-|
|`-fPIC`	|Option Flag|builds shared library out of object files|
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
