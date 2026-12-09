# 01 — Object Files  
  
## 1. The relocatable object file  
Our `main.cpp` currently contains:  
  
#### **main.cpp**(actual copy)
```C++
#include "numbers.h"

int main()
{
    return add(5, 10);
}
```  
  
And our `add.cpp` contains:
#### **add.cpp**(actual copy)
```C++
#include "numbers.h"

int add(int a, int b)
{
    return a + b;
}
```  
  
## 1.1 — Establishing our context  
Before we start inspecting ELF files, let's establish exactly where we are within the compilation pipeline.  
```mermaid
flowchart TD
    A["Source file: main.cpp"]
    B["Preprocessed source: main.ii"]
    C["Assembly source: main.s"]
    D["Relocatable object file: main.o"]
    E["Executable: main"]

    A -->|Preprocessing| B
    B -->|Compilation| C
    C -->|Assembly| D
    D -->|Linking| E

    F["Current focus"] -.-> D

    style D fill:#64748b,stroke:#94a3b8,stroke-width:3px,color:#fff
```
> **1.1a:** We'll focus on the highlighted block(**Relocatable object file: main.o**)  
  
## 1.2 — Constructing the object files  
Let's generate fresh object files with our existing source code.  
```Bash
mdkir -p build 

g++ -c src/main.cpp -o build/main.o
g++ -c src/add.cpp -o build/add.o
g++ -c src/subtract.cpp -o build/subtract.o
g++ -c src/multiply.cpp -o build/multiply.o
```  
  
Now, instead of immediately linking them together, let's inspect their file types.
```Bash
file build/*.o
```  
  
**Output:**
```Bash
build/add.o:      ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
build/main.o:     ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
build/multiply.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
build/subtract.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
```  
  
The `file` utility identifies each of these as ELF relocatable object files on our Linux environment.  
  
## 1.3 — Our first investigation  
We'll use two familiar tools and begin exploring a third in greater detail.  
  
|**Tool**|	**Purpose in this experiment**|
|:-|:-|
|`g++`|	Generates our object files.|
|`file`|	Identifies the type and format of each file.|
|`readelf`|	Examines the internal structure of ELF files.|
|||  
We'll run the following:
```Bash
readelf -h build/main.o
```  
  
Before executing `readelf`, I'd like us to consider something.  
  
Our `main.cpp` calls `add(5, 10)`, but the definition of `add()` resides in a completely separate translation unit.  
  
We've successfully constructed `main.o` without supplying `add.o` to the compiler.  
  
**Why is the toolchain able to produce a valed object file for `main.cpp` even though it doesn't have the definition of `add()`?**  
  
Furthermore, **what information do we think `main.o` must retain about `add()` so that the linker can eventually connect the function call to its definition?**  
  
---  
  
### **Why is the toolchain able to produce a valed object?**
  
At the compilation stage, the compiler actually knows quite a bit about `add()` because of the declaration in `numbers.h`:
```C++ 
int add(int a, int b);
```  
  
From this declaration, the compiler knows:  
- The function's name. 
- The number of parameters. 
- The types of its parameters.  
- The functions return type.  
  
This is sufficient information for the compiler to generate the instructions necessary to call the function. It doesn't need to know how the function is implemented or where its machine code will ultimately reside.  
  
### **What must `main.o` retain?**  
  
There are two particularly important pieces of information that the object file must retain for the linker. The **symbol table** and the **relocation information**.  
  
main.o
---  

### **Machine code:**
Contain the instructions for main(), including the function call.  
  
### **Symbol table:**
|**Symbol**| **Status**|
|:-|:-|
|main|  Defined|
|add(int, int)| Undefined|
  
### **Relocation information:**
Identifies where and how the machine code needs to be adjusted when the linker resolves the reference to add().  

---  
> Conceptual representation showing only the portions relevant to our discussion, not the complete ELF structure.  
  
These give us two fundamental linker responsibilities that we'll investigate in considerable detail later.  
  
|Responsibility|	Purpose|
|:-|:-|
|Symbol resolution|	Determines which definition satisfies a symbol reference.|
|Relocation|	Adjusts code or data to account for resolved symbol locations and final addresses.|  
  
### A small follow-up question  
Suppose we removed the following line from `main.cpp`:  
```C++
#include "numbers.h"
```  
  
Leaving us with:  
```C++
int main()
{
    return add(5,10);
}
```  
  
And then attempted to compile it:  
```Bash
g++ -c src/main.cpp -o build/main.o
```  

**Output:**
```Bash
ELF Header:
  Magic:   7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00 
  Class:                             ELF64
  Data:                              2's complement, little endian
  Version:                           1 (current)
  OS/ABI:                            UNIX - System V
  ABI Version:                       0
  Type:                              REL (Relocatable file)
  Machine:                           Advanced Micro Devices X86-64
  Version:                           0x1
  Entry point address:               0x0
  Start of program headers:          0 (bytes into file)
  Start of section headers:          528 (bytes into file)
  Flags:                             0x0
  Size of this header:               64 (bytes)
  Size of program headers:           0 (bytes)
  Number of program headers:         0
  Size of section headers:           64 (bytes)
  Number of section headers:         13
  Section header string table index: 12
``` 