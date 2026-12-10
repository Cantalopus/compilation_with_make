# 01 — Object Files  
  
## 1. The relocatable object file  
Our `main.cpp` currently contains:  
  
**main.cpp**(actual copy)
```C++
#include "numbers.h"

int main()
{
    return add(5, 10);
}
```  
  
And our `add.cpp` contains:
**add.cpp**(actual copy)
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
  
## 1.2 —— Constructing the object files  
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
  
**Why is the toolchain able to produce a valed object?**
  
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
  
**What must `main.o` retain?**  
  
There are two particularly important pieces of information that the object file must retain for the linker. The **symbol table** and the **relocation information**.  
  
main.o
---  

**Machine code:**
Contain the instructions for main(), including the function call.  
  
**Symbol table:**
|**Symbol**| **Status**|
|:-|:-|
|main|  Defined|
|add(int, int)| Undefined|
|||
  
**Relocation information:**
Identifies where and how the machine code needs to be adjusted when the linker resolves the reference to add().  

---  
> Conceptual representation showing only the portions relevant to our discussion, not the complete ELF structure.  
  
These give us two fundamental linker responsibilities that we'll investigate in considerable detail later.  
  
|Responsibility|	Purpose|
|:-|:-|
|Symbol resolution|	Determines which definition satisfies a symbol reference.|
|Relocation|	Adjusts code or data to account for resolved symbol locations and final addresses.|  
|||
  
A small follow-up question:  
    
Suppose we removed the following line from `main.cpp`:  
```C++
#include "numbers.h"
```  
  
Leaving us with(actual copy):  
```C++
//#include "numbers.h"

int main()
{
    return add(5, 10);
}
```  
  
And then attempted to compile it:  
```Bash
g++ -c src/main.cpp -o build/main.o
```  
  
**Would the compilation still succeed?**  
  
Remember, we're still only producing a relocatable object file, not attempting to link anything.  
  
Let's try to reason through the *'Why'* before inspecting the ELF header.  

- **The compiler required the declaration but not, neccessarily, the definition!!!**  

Let's establish the definition here:  
  
|**Function information**|	**Required when compiling** `main.cpp`?|
|:-|:-|
|Declaration of `add()`|  Yes|
|Definition of `add()`|  No|
|Final address of `add()`|  No|
|||  
  
## 1.4 — Examining the ELF header  
Let's return to our original implementation, with the `#include "numbers.h"` intact.  
  
**main.cpp**(actual copy)
```C++
#include "numbers.h"

int main()
{
    return add(5, 10);
}
```  
  
**And, now, we'll run:**
```Bash
file build/*.o
```
  
**Followed by:**
```Bash
readelf -h build/main.o
```  
  
But.. before examining the output, let's introduce two terms:  
  
|**Term**|	**Definition**|
|:-|:-|
|ELF|	Executable and Linkable Format — a binary file format used for object files, executables, shared libraries, and core dumps.|
|ELF header|	A structure at the beginning of an ELF file that describes its format, target architecture, file type, and the locations of other important structures.|  
||| 
  
One important thing to recognize here is that **ELF file that describes its format**, target architecture, file type, and the locations of other important structures.  
> **Remember**: *ELF stands for Executable and **LINKABLE** format!!!*  
  
> **Important:** Our `main.o` and our eventual executable will both use the ELF format, but they will represent different types of ELF files.  
  
**Now, let's examine the output:**

**Output:**
```Bash

File: build/add.o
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
  Start of section headers:          472 (bytes into file)
  Flags:                             0x0
  Size of this header:               64 (bytes)
  Size of program headers:           0 (bytes)
  Number of program headers:         0
  Size of section headers:           64 (bytes)
  Number of section headers:         12
  Section header string table index: 11

File: build/main.o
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

File: build/multiply.o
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
  Start of section headers:          480 (bytes into file)
  Flags:                             0x0
  Size of this header:               64 (bytes)
  Size of program headers:           0 (bytes)
  Number of program headers:         0
  Size of section headers:           64 (bytes)
  Number of section headers:         12
  Section header string table index: 11

File: build/subtract.o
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
  Start of section headers:          480 (bytes into file)
  Flags:                             0x0
  Size of this header:               64 (bytes)
  Size of program headers:           0 (bytes)
  Number of program headers:         0
  Size of section headers:           64 (bytes)
  Number of section headers:         12
  Section header string table index: 11
```  
  
### 1.4.1 — ELF file type  
Let's begin with the field:  
```text
Type: REL (Relocatable file)
```  
  
All four of our object files have this same type.  
  
ELF defines several file types:  
  
|ELF type|	Constant|	Description|
|:-|:-|:-|
|`REL`|	`ET_REL`|	Relocatable object file|
|`EXEC`| `ET_EXEC`|	Executable file|
|`DYN`|	`ET_DYN`|	Shared object or position-independent executable|
|`CORE`| `ET_CORE`|	Core dump file|
|`NONE`| `ET_NONE`|	No specified file type|  
  
We're currently concerned with `ET_REL`.  
  
A relocatable object file contains compiled machine code, data, and potentially additional information required by the linker. It's code and data have not yet been assigned their final memory addresses.  
  
The linker can combine multiple relocatable object files into another ELF file. 
```mermaid
flowchart TD
    A["main.o — ET_REL"]
    B["add.o — ET_REL"]
    C["subtract.o — ET_REL"]
    D["multiply.o — ET_REL"]

    A --> L["Linker"]
    B --> L
    C --> L
    D --> L

    L --> E["Executable — ET_EXEC or ET_DYN"]
```  
  
### 1.4.2 — Comparing our ELF headers  
  
Let's focus on several fields from our actual output for comparison.  
  
|**Header field**|	**add.o**|	**main.o**|	**multiply.o**|	**subtract.o**|
|:-|:-|:-|:-|:-|
|ELF class|	ELF64|	ELF64|	ELF64|	ELF64|
|Header size|	64|	64|	64|	64|
|Entry point address|	0x0|	0x0|	0x0|	0x0|
|Program headers|	0|	0|	0|	0|
|Section headers|	12|	13|	12|	12|
|Section header table offset|	472|	528|	480|	480|
|Section header string table index|	11|	12|	11|	11|  
||||||  
  
Notice that `main.o` is different from the other three object files.  
  
It contains **one additional section header**.  
  
That's particularly interesting give our previous discussion about symbol resolution and relocation.  
  
### 1.4.3 — Sections and segments  
Before we investigate that additional section, Let's introduce two fundamental ELF concepts.  
  
|**Term**	|**Primary purpose**|
|:-|:-|
|Section|	Organizes information within an ELF file, particularly for linking and inspection.|
|Segment|	Describes how portions of an ELF file are mapped into memory or otherwise handled during program loading.|
|Section header|	Describes an individual section.|
|Program header|	Describes an individual segment.|  
|||  
  
Broadly speaking, ELF provides two differnt views of a binary file.  
```mermaid
flowchart TD
    A["ELF File"]

    A --> B["Linking View"]
    A --> C["Execution View"]

    B --> D["Section Header Table"]
    D --> E["Sections"]

    C --> F["Program Header Table"]
    F --> G["Segments"]
```  
  
These aren't necessarily seperate copies of the file's contents. They are different ways of describing and organizing its contents.  
  
We'll explore this distinction in greater detail later.  
  
---  
  
#### Review question #2  
Consider these four fields from main.o:
```text
Type:                       REL (Relocatable file)
Entry point address:        0x0
Number of program headers:  0
Number of section headers:  13
```  
  
Given what we already know about compilation and linking:  
  
- Why do we think our relocatable object files have no program headers and no designated entry point?
- Why might main.o require an additional section compared with `add.o`, `subtract.o`, and `multiply.o`?  
  
We're not worried about knowing the name of that additional section yet. We're interested in whether we can reason our way toward its purpose.  
  
Afterward, we'll verify our predictions using:
```Bash
readelf -SW build/main.o
readelf -SW build/add.o
```  
  
`-S` displays the section headers, and `-W` requests wide output, preventing long fields from being split across multiple lines.  
  
This is where we'll start seeing the actual internal organization of our object files.  
  
## 1.5 — Examining ELF section headers  
Let's introduce another `readelf` option.  
  
|**Option**|	**Long form**|	**Description**|
|:-|:-|:-|
|-h|	--file-header|	Displays the ELF file header.|
|-S|	--section-headers|	Displays the section header table.|
|-W|	--wide|	Prevents output from being wrapped to fit a narrow display.|
||||  
  
We'll execute:  
```Bash
readelf -SW build/main.o
readelf -SW build/add.o
```  
  
**readelf -SW build/main.o:**
```text
There are 13 section headers, starting at offset 0x210:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        0000000000000000 000040 00001a 00  AX  0   0  1
  [ 2] .rela.text        RELA            0000000000000000 000170 000018 18   I 10   1  8
  [ 3] .data             PROGBITS        0000000000000000 00005a 000000 00  WA  0   0  1
  [ 4] .bss              NOBITS          0000000000000000 00005a 000000 00  WA  0   0  1
  [ 5] .comment          PROGBITS        0000000000000000 00005a 00002e 01  MS  0   0  1
  [ 6] .note.GNU-stack   PROGBITS        0000000000000000 000088 000000 00      0   0  1
  [ 7] .note.gnu.property NOTE            0000000000000000 000088 000020 00   A  0   0  8
  [ 8] .eh_frame         PROGBITS        0000000000000000 0000a8 000038 00   A  0   0  8
  [ 9] .rela.eh_frame    RELA            0000000000000000 000188 000018 18   I 10   8  8
  [10] .symtab           SYMTAB          0000000000000000 0000e0 000078 18     11   3  8
  [11] .strtab           STRTAB          0000000000000000 000158 000018 00      0   0  1
  [12] .shstrtab         STRTAB          0000000000000000 0001a0 00006c 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
```  
  
**readelf -SW build/add.o:**
```text
There are 12 section headers, starting at offset 0x1d8:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        0000000000000000 000040 000018 00  AX  0   0  1
  [ 2] .data             PROGBITS        0000000000000000 000058 000000 00  WA  0   0  1
  [ 3] .bss              NOBITS          0000000000000000 000058 000000 00  WA  0   0  1
  [ 4] .comment          PROGBITS        0000000000000000 000058 00002e 01  MS  0   0  1
  [ 5] .note.GNU-stack   PROGBITS        0000000000000000 000086 000000 00      0   0  1
  [ 6] .note.gnu.property NOTE            0000000000000000 000088 000020 00   A  0   0  8
  [ 7] .eh_frame         PROGBITS        0000000000000000 0000a8 000038 00   A  0   0  8
  [ 8] .rela.eh_frame    RELA            0000000000000000 000158 000018 18   I  9   7  8
  [ 9] .symtab           SYMTAB          0000000000000000 0000e0 000060 18     10   3  8
  [10] .strtab           STRTAB          0000000000000000 000140 000012 00      0   0  1
  [11] .shstrtab         STRTAB          0000000000000000 000170 000067 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
```  
  
We'll use `add.o` as our baseline and compare it against `main.o`.  
  
**Our objective right now is simply to identify the additional section and understand why it exists.** We don't need to understand every other section just yet.  
  
We idenify the additional section as:  
```text
  [ 2] .rela.text        RELA            0000000000000000 000170 000018 18   I 10   1  8
```  
  
Which is a **relocation section associated with the `.text` section.**  
  
Let's examine what we've discovered.  
  
### 1.5.1 — The `.rela.text` section  
```text
  [ 2] .rela.text        RELA            0000000000000000 000170 000018 18   I 10   1  8
```  
  
Before breaking down every field, let's understand the relationship between three important ELF sections.  
  
|**Section**|	**Purpose**|
|:-|:-|
|`.text`|	Contains executable machine instructions.|
|`.symtab`|	Contains the symbol table.|
|`.rela.text`|	Contains relocation entries describing locations within .text that require adjustment.|
|||  
  
These three sections work together to provide the linker with the information necessary to resolve and relocate our function call.  
```mermaid
flowchart TD
    A[".rela.text — Relocation entries"]
    B[".text — Machine instructions"]
    C[".symtab — Symbol table"]

    A -->|"Where to apply relocation"| B
    A -->|"Which symbol is referenced"| C
    B --> D["Call to add()"]
    C --> E["Undefined symbol: add(int, int)"]
```  
  
#### **Understanding the section name**
Let's break down `.rela.text` itself.  
  
|Component|	Meaning|
|:-|:-|
|`.rel`|	Relocation|
|`a`|	Indicates an explicit addend is stored in each relocation entry.|
|`.text`|	The section to which these relocations apply.|
|||  
  
We won't worry about what an *addend* is just yet. We'll explore that when we examine an actual relocation entry.  
  
### 1.5.2 — Examining the relocation entries  

#### What is a relocation entry?  
  
A relocation entry is a record within an object file that tells the linker where and how to modify code or data to account for the placement of symbols during linking.  
  
For example, when `main.o` is constructed, the machine instruction that calls `add()` can be generated, but the displacement necessary to reach `add()` cannot yet be determined.  
  
A relocation entry provides the linker with the information necessary to calculate and insert that displacement.  
```mermaid
flowchart LR
    A["Object file"] --> B["Machine code"]
    A --> C["Relocation entries"]

    B --> D["Linker"]
    C --> D

    D --> E["Modified machine code"]
```  
  
#### Displaying relocation entries  
The `readelf` utility provides the following options for inspecting relocation information.  
  
|Option|	Long form|	Description|
|:-|:-|:-|
|-r|	--relocs|	Displays relocation entries.|
|-W|	--wide|	Displays output in wide format.|
||||  
  
To examine the relocation entries within `main.o`:
```Bash
readelf -rw build/main.o
```  
  
**Output:**
```Bash

Relocation section '.rela.text' at offset 0x170 contains 1 entry:
    Offset             Info             Type               Symbol's Value  Symbol's Name + Addend
0000000000000013  0000000400000004 R_X86_64_PLT32         0000000000000000 _Z3addii - 4

Relocation section '.rela.eh_frame' at offset 0x188 contains 1 entry:
    Offset             Info             Type               Symbol's Value  Symbol's Name + Addend
0000000000000020  0000000200000002 R_X86_64_PC32          0000000000000000 .text + 0
```  
  
Each row represents an individual relocation entry.  
  
For now, we'll concentrate exclusively on the entry within `.rela.text`.  
  
#### Anatomy of a relocation entry  
  
A relocation entry of type `RELA` contains three fields.  
  
|**ELF structure member**|	**Name**|	**Purpose**|
|:-|:-|:-|
|`r_offset`|	Relocation offset|	Identifies the location requiring modification.|
|`r_info`|	Relocation information|	Encodes the referenced symbol's table index and the relocation type.|
|`r_addend`|	Relocation addend|	Contains a constant used in the relocation calculation.|
|||| 
  
The corresponding ELF64 data structure is:
```C 
typedef struct {
    Elf64_Addr   r_offset;
    Elf64_Xword  r_info;
    Elf64_Sxword r_addend;
}Elf64_Rela;
```  
  
Each member occupies eight bytes, giving the structure a total size of 24 bytes.  
![Elf64_Rela structure — 24 bytes](diagrams/elf64_rela_structure.svg)  
  
Notice that that `readelf` displays more information than three members of this structure. This is because it decodes `r_info` and consults the symbol table to provide human-readable information.  
  
#### Interpreting our relocation entry  
Let's examine the individual values from our `.rela.text` relocation entry.  
  
|Displayed field|	Value|	Meaning|
|:-|:-|:-|
|Offset|	0x13|	The offset within .text where the modification must occur.|
|Info|	0x400000004|	Encodes symbol table index 4 and relocation type 4.|
|Type|	R_X86_64_PLT32|	Specifies a 32-bit PC-relative relocation associated with a PLT entry; it may be resolved directly to the function.|
|Symbol's Value|	0x0|	The current symbol value, which is zero for our undefined symbol.|
|Symbol's Name|	_Z3addii|	The mangled name of add(int, int).
|Addend|	-4|	A constant used in the relocation calculation.|
||||  
  
#### Examining the location requiring relocation  
We now know that our relocation entry identifies offset `0x13` within `.text` as the location requiring modification.  
  
Let's examine that location directly.  
  
The `objdump` utility provides several useful options for doing this.  
  
|Option|	Long form|	Description|
|:-|:-|:-|
|`-d`|	`--disassemble`|	Disassembles executable machine instructions.|
|`-r`|	`--reloc`|	Displays relocation entries.|
|`-C`|`--demangle`|	Converts mangled symbol names into human-readable names.|
||||  
  
**Execute:**
```Bash
objdump -drC build/main.o
```  
  
**Output:**
```text

build/main.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <main>:
   0:   f3 0f 1e fa             endbr64 
   4:   55                      push   %rbp
   5:   48 89 e5                mov    %rsp,%rbp
   8:   be 0a 00 00 00          mov    $0xa,%esi
   d:   bf 05 00 00 00          mov    $0x5,%edi
  12:   e8 00 00 00 00          call   17 <main+0x17>
                        13: R_X86_64_PLT32      add(int, int)-0x4
  17:   90                      nop
  18:   5d                      pop    %rbp
  19:   c3                      ret 
```  
  
The `call` instruction consists of five bytes:  
![Elf32 call instruction — 24 bytes](diagrams/32_bit_relative_displacement.svg)  
  
Our output confirms that the relocation entry identifies the four bytes immediately following the `call` opcode.  
  
Let's isolate the relevant portion:
```asm
12: e8 00 00 00 00    call 17 <main+0x17>
        13: R_X86_64_PLT32 add(int, int)-0x4
17: 90                nop
```  
  
We now have three important offsets within `text`:  
  
|**Offset**|	**Description**|
|:-|:-|
|0x12|	Beginning of the call instruction.|
|0x13|	Beginning of the four-byte displacement requiring relocation.|
|0x17|	Beginning of the next instruction (nop).|
|||  
  
Notice that `objdump` currently displays `call 17`. This is because the displacement is zero. It does not mean that `add()` is located at 0x17.  
  
### 1.5.3 — Applying the relocation  
  
**Calculating the relative displacement**  
  
On x86-64, a relative `call` instruction specifies its destination relative to the address of the instruction immediately following it. 