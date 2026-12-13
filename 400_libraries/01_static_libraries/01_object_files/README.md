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
  
**Why is the toolchain able to produce a valid object file for `main.cpp` even though it doesn't have the definition of `add()`?**  
  
Furthermore, **what information do we think `main.o` must retain about `add()` so that the linker can eventually connect the function call to its definition?**  
  
---  
  
**Why is the toolchain able to produce a valid object?**
  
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

- **The compiler requires the declaration but not, neccessarily, the definition!!!**  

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
  
Therefor, the displacement we need is:  

$$
\text{Displacement} = \text{Target address} - \text{Next instruction address}
$$  
  
#### The relocation formula  
  
Our relocation entry specifies the relocation type `R_X86_64_PLT32`, which uses the following calculation:  
  
$$
S+A-P
$$  
  
|Variable|	Description|
|:-|:-|
|$S$|	Address of the PLT entry, or the function itself when the linker resolves the call directly.|
|$A$|	Addend stored in the relocation entry.|
|$P$|	Address of the location requiring relocation.|
|||  
  
### 1.5.4 — Examining the relocation instruction  
We've established that the linker will calculate the relative displacement using:
  
$$
S+A-P
$$  
  
Now we'll verify that calculation against the actual machine code produced by the linker.  
  
**Before linking:**  
```asm
12: e8 00 00 00 00    call 17 <main+0x17>
        13: R_X86_64_PLT32 add(int, int)-0x4
17: 90                nop
```  
  
Our objective is to determine what values replace those four zero bytes and why.  
  
**Linking the object files:**
```Bash
g++ build/main.o build/add.o -o build/main_relocation
```  
  
#### Examining the linked executable  
Disassemble the `main()` function:  
```Bash
objdump -dC --disassemble=main build/main_relocation
```

**Output:**
```asm

build/main_relocation:     file format elf64-x86-64


Disassembly of section .init:

Disassembly of section .plt:

Disassembly of section .plt.got:

Disassembly of section .text:

0000000000001129 <main>:
    1129:       f3 0f 1e fa             endbr64 
    112d:       55                      push   %rbp
    112e:       48 89 e5                mov    %rsp,%rbp
    1131:       be 0a 00 00 00          mov    $0xa,%esi
    1136:       bf 05 00 00 00          mov    $0x5,%edi
    113b:       e8 03 00 00 00          call   1143 <add(int, int)>
    1140:       90                      nop
    1141:       5d                      pop    %rbp
    1142:       c3                      ret    

Disassembly of section .fini:
```  
  
**Obtian the address of the `add()` function:
```Bash
nm -nC build/main_relocation | grep 'add(int, int)'
```  
  
From these outputs, we can obtain everything necessary to perform the relocation calculation manually.  
  
|**Variable**|	**Description	Where to obtain it**|
|:-|:-|
|$S$|	Address of add()	nm output|
|$A$|	Addend (-4)	Original relocation entry|
|$P$|	Address of the first byte of the displacement field	objdump output|
|||  
  
> **Remember:** That $P$ is **the address of the displacement field, not the address of the `call` opcode or the next instruction.**  
  
#### Comparing the instructions before and after linking  
**Before linking(`main.o`):**  
```asm 
12: e8 00 00 00 00    call 17 <main+0x17>
        13: R_X86_64_PLT32 add(int, int)-0x4
17: 90                nop
```  
  
**After linking(main_relocation):**  
```asm
113b: e8 03 00 00 00    call 1143 <add(int, int)>
1140: 90                nop
```  
  
Notice that the linker has replaced `00 00 00 00` with `03 00 00 00`. 
![Machine code before and after relocation](diagrams/relocation_before_after.svg)  
  
**Calculating the relocation value manually**  
Our relocation formula for this directly resolved call is:  
  
$$
S+A-P
$$  
  
Substituting in, these values:  
  
$$
\begin{aligned}
S+A-P &= \texttt{0x1143}-4-\texttt{0x113c}\\
      &= \texttt{0x1143}-\texttt{0x1140}\\
      &= \boxed{\texttt{0x3}}
\end{aligned}
$$  
  
#### Encoding the displacement  
The calculated displacement is represented as a signed 32-bit integer and stored in little-endian byte order.  
  
|Representation|	Value|
|:-|:-|
|Decimal|	3|
|Hexadecimal (32-bit)|	0x00000003|
|Little-endian byte order	03 00 00 00|
|||  
  
This matches the machine code generated by our linker exactly:
```asm
113b: e8 03 00 00 00    call 1143 <add(int, int)>
```  
  
We have now experimentally verified how the linker applied our relocation entry.  
  
#### **Review Question:**  
  
Now that we've completely examined this mechanism, we have all the information necessary to reason through a variation of our experiment.  
  
Suppose the linker had instead placed `add()` at address `0x1100`, while everything else remained unchanged.  
  
|**Variable**|	**Value**|
|:-|:-|
|$S$|	0x1100|
|$A$|	-4|
|$P$|	0x113c|
|||  
  
What would the resulting displacement be, and what four bytes would the linker write into the `call` instruction?  
  
$$
\begin{aligned}
S+A-P &= \texttt{0x1100}-4-\texttt{0x113C}\\
&=\texttt{0x1100}-\texttt{0x1140}\\
&=-\texttt{0x40}
\end{aligned}
$$  
  
|**Representation**|	**Value**|
|:-|:-|
|Signed decimal|	-64|
|Signed hexadecimal|	-0x40|
|32-bit two's complement|	0xFFFFFFC0|
|Little-endian byte order|	C0 FF FF FF|
|||  
  
**The resulting instruction would be:**  
```asm
113b: e8 c0 ff ff ff    call 1100 <add(int, int)>
```  
  
## 1.6 — Symbol Resolution  
In our previous experiment, we examined how the linker applied a relocation using:  
  
$$
S + A - P  
$$  
  
$$
OR
$$  
  
$$
L + A - P
$$  
  
However, we already knew the value of $S$, the address of `add(int, int)`.  
  
Now we're going to examine **how the linker identifies the symbol definition associated with that relocation entry in the first place.**  
  
### 1.6.1 Examining the symbol table  
A **symbol table** is a collection of records describing symbols defined or reference within an object file. These records provide information such as a symbol's name, value, size, type, binding, and associated section.  
  
The linker uses this information to associate undefined symbol references with their corresponding definitions.  
  
Recall our two source files:  
  
**main.cpp**
```C++
#include "numbers.h"

int main()
{
    return add(5, 10);
}
```  
  
**add.cpp**
```C++
#include "numbers.h"

int add(int a, int b)
{
    return a + b;
}
```  
  
When these translation units are compiled separately, their resulting object files contain different symbol table entries for `add(int, int)`.  
```mermaid
flowchart TD
    subgraph M["main.o"]
        A["Symbol table"]
        A --> B["main() — Defined"]
        A --> C["add(int, int) — Undefined"]
    end

    subgraph N["add.o"]
        D["Symbol table"]
        D --> E["add(int, int) — Defined"]
    end

    C -->|"Reference resolved by linker"| E
```  
  
#### Displaying the symbol tables  
We've previously used `nm` to inspect symbols. However, `readelf` provides a more detailed representation of the actual ELF symbol table.  
  
|**Program**|	**Option**|	**Long form**|	**Description**|
|:-|:-|:-|:-|
|`readelf`|	`-s`|	`--syms`|	Displays symbol table entries.|
|`readelf`|	`-W`|	`--wide`|	Displays output in wide format.|
|`readelf`|	`-C`|	`--demangle`|	Demangles symbol names.|
|||||  
  
**Execute:**  
```Bash
readelf -sW build/main.o
readelf -sW build/add.o
```  
  
**Output(main.o):**
```Bash

Symbol table '.symtab' contains 5 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS main.cpp
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000000    26 FUNC    GLOBAL DEFAULT    1 main
     4: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND _Z3addii
```  
  
**Output(add.o):**
```Bash

Symbol table '.symtab' contains 4 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS add.cpp
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000000    24 FUNC    GLOBAL DEFAULT    1 _Z3addii
```  
  
We are deliberately leaving the symbol names mangled for this experiment because we'll be examining the relationship between the symbol table and our relocation entry.  
  
Remember our original relocation entry:
```text
Offset            Info              Type
0000000000000013  0000000400000004  R_X86_64_PLT32
```  
  
The `Info` field encodes two pieces of information:  
  
|**Information**|	**Value**|
|:-|:-|
|Symbol table index|	`4`|
|Relocation type|	`4`|
|||  
  
Our first objective is to locate **symbol table entry number 4 within `main.o`** and examine the information it contains.  
  
Let's begin by examining the structure of a symbol table entry before investigating how the linker resolves the symbol.  
  
### 1.6.2 — Anatomy of a symbol table entry  
Each row in `.symtab` represents an individual symbol table entry.  
  
|**Field**|	**Meaning**|
|:-|:-|
|Num|	Index of the entry within the symbol table.|
|Value|	Value associated with the symbol. For a defined function in a relocatable object file, this is its offset within its section.|
|Size|	Size associated with the symbol, in bytes.|
|Type|	Classification of the symbol, such as a function, object, or section.|
|Bind|	Determines the symbol's binding and how it participates in symbol resolution.|
|Vis|	Controls the symbol's visibility to other components.|
|Ndx|	Index of the section associated with the symbol, or a special value such as UND or ABS.|
|Name|	Name associated with the symbol.|
|||  
  
The ELF64 symbol structure  
Just as a relocation entry is represented by an `Elf64_Rela` structure, an ELF64 symbol table entry is represented by an `Elf64_Sym` structure.  
```C
typedef struct {
    Elf64_Word    st_name;
    unsigned char st_info;
    unsigned char st_other;
    Elf64_Section st_shndx;
    Elf64_Addr    st_value;
    Elf64_Xword   st_size;
} Elf64_Sym;
```  
  
|**Structure member**|	**Size**|	**Corresponding `readelf` field**|
|:-|-:|:-|
|`st_name`|	4 bytes|	Name|
|`st_info`|	1 byte|	Type and Bind|
|`st_other`|	1 byte|	Vis|
|`st_shndx`|	2 bytes|	Ndx|
|`st_value`|	8 bytes|	Value|
|`st_size`|	8 bytes|	Size|
|**Total**|	**24 bytes**|	|
||||  
  
Notice that `Num` isn't stored as a member of the structure. It is simply the entry's index within the symbol table.  
  
Also, `st_name` does not contain the symbol name itself. It contains an offset into the associated string table(`.strtab` in our object files).  
  
### 1.6.3 — Comparing difined and undefined symbols  
Let's isolate the entries associated with `add(int, int)`.  
  
**main.o:**
```text
Num: Value            Size Type    Bind   Vis      Ndx Name
  4: 0000000000000000    0 NOTYPE  GLOBAL DEFAULT  UND _Z3addii
```  
  
**add.o:**
```text
Num: Value            Size Type    Bind   Vis      Ndx Name
  3: 0000000000000000   24 FUNC    GLOBAL DEFAULT    1 _Z3addii
```
  
Comparing the two entries:
|**Field**|	**`main.o`**|	**`add.o`**|
|:-|:-|:-|
|Num|	4|	3|
|Value|	`0x0`|	`0x0`|
|Size|	0|	24|
|Type|	`NOTYPE`|	`FUNC`|
|Bind|	`GLOBAL`|	`GLOBAL`|
|Vis|	`DEFAULT`|	`DEFAULT`|
|Ndx|	`UND`|	`1`|
|Name|	`_Z3addii`|	`_Z3addii`|
||||  
  
There are several important differences here.  
  
**The `Ndx` field**  
In `main.o`, the symbol has a section index of `UND`, meaning that the symbol is undefined within this object file.  
  
In `add.o`, the symbol has a section index of `1`, which corresponds to its `.text` section.  
  
**The `Value` field**  
Both symbols have a value of `0x0`, but these values have different meanings.  
- In `main.o`, the symbol is undefined, so its value does not identify a location.  
- In `add.o`, the symbol is defined at offset `0x0` within `.text`.  
  
**A symbol value of zero does not necessarily indicate an undefined symbol.** We must also consider its section index.  
  
**The `Size` field**  
In `add.o`, the function occupies 24 bytes of machine code. In `main.o`, the undefined symbol has no recorded size.  
  
We can verify the size and location of the function by disassembling `add.o`:
```Bash
objdump -dC build/add.o
```  
  
**Output:**
```text

build/add.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <add(int, int)>:
   0:   f3 0f 1e fa             endbr64 
   4:   55                      push   %rbp
   5:   48 89 e5                mov    %rsp,%rbp
   8:   89 7d fc                mov    %edi,-0x4(%rbp)
   b:   89 75 f8                mov    %esi,-0x8(%rbp)
   e:   8b 55 fc                mov    -0x4(%rbp),%edx
  11:   8b 45 f8                mov    -0x8(%rbp),%eax
  14:   01 d0                   add    %edx,%eax
  16:   5d                      pop    %rbp
  17:   c3                      ret  
```  
  
### 1.6.4 — Connecting the relocation entry to the symbol table  
Recall the relocation entry in `main.o`:
```text
Offset            Info              Type
0000000000000013  0000000400000004  R_X86_64_PLT32
```  
  
The upper 32 bits of `r_info` contain the symbol table index, while the lower 32 bits contain the relocation type.  
![ELF64 r_info structure](diagrams/elf64_r_info_structure.svg)  
  
The relocation entry does not directly store the name `_Z3addii`. Instead, it references symbol table entry number 4, which provides the symbol name through the string table.  
```mermaid
flowchart TD
    subgraph M["main.o"]
        R[".rela.text"]
        I["r_info: 0000000400000004"]
        S[".symtab — Entry 4"]
        T[".strtab — _Z3addii"]

        R --> I
        I -->|"Symbol index: 4"| S
        S -->|"st_name"| T
    end

    subgraph A["add.o"]
        D[".symtab — Entry 3"]
        N[".strtab — _Z3addii"]

        D -->|"st_name"| N
    end

    T -->|"Linker matches symbol names"| N
```  
This is the relationship between our relocation entry, symbol table, and string table.  
  
---  
  
#### Our next investigation  
We've now encontered three ELF sections that work together:  
  
|**Section**|	**Responsibility**|
|:-|:-|
|`.rela.text`|	Describes the modifications required within `.text`.|
|`.symtab`|	Contains records describing symbols.|
|`.strtab`|	Stores the names associated with those symbols.|
|||  
  
Let's inspect the string tables directly.  
  
|Option|	Long form|	Description|
|:-|:-|:-|
|-p|	--string-dump|	Displays the printable strings within a specified section.|
|||  
```Bash
readelf -p .strtab build/main.o
readelf -p .strtab build/add.o
```
  
We'll examine these outputs to establish exactly where the symbol names are stored and how `st_name` references them.  
  
### 1.6.5 — Examining the string table(`.strtab`)  
A **string table** is an ELF section containing a seqence of null-terminated character strings. Rather than storing symbol names directly within symbol tables entries, ELF stores offsets referencing strings within the associated string table.  
  
This is the purpose of the `st_name` member or the `Elf64_Sym` structure.  
```C
Elf64_Word st_name;
```  
  
This member is a 4-byte unsigned integer representing a byte offset into the associated string table.  
  
#### **Comparing our string tables**  
  
**main.o:**  
```text
String dump of section '.strtab':
  [     1]  main.cpp
  [     a]  main
  [     f]  _Z3addii
```  
  
**add.o:**
```text
String dump of section '.strtab':
  [     1]  add.cpp
  [     9]  _Z3addii
```  
  
The numbers enclosed in square brackets represent **hexadecimal byte offsets relative to the beginning of the string table**, not symbol table indices.  
  
|**String**|	**Offset in `main.o`**|	**Offset in `add.o`**|
|:-|:-|:-|
|`main.cpp`|	`0x01`|	—|
|`add.cpp`|	—|`0x01`|
|`main`|	`0x0A`|	—|
|`_Z3addii`|	`0x0F`|	`0x09`|
||||  
  
Notice that the same symbol name, `_Z3addii`, is stored at different offsets within the two string tables.  
  
#### Internal representation of a string table  
Strings are stored as a consecutive bytes, with each string terminated by a null character(`\0`).  
  
The contents of `.strtab` in `main.o` can be represented as:
```text
\0main.cpp\0main\0_Z3addii\0
```  
  
|**Starting offset**|	**Contents**|	**Size (including null terminator)**|
|:-|:-|:-|
|`0x00`|	`\0`|	1 byte|
|`0x01`|	`main.cpp\0`|	9 bytes|
|`0x0A`|	`main\0`|	5 bytes|
|`0x0F`|	`_Z3addii\0`|	9 bytes|
|   |**Total**|	**24 bytes**|  
||||  
  
The first byte of the string table is reserved for a null character, allowing a string offset of zero to represent an empty string.  
  
#### Connecting `.symtab` and `.strtab`  
We can now extablish the values of `st_name` for our two symbol table entries associated with `add(int, int)`.  
  
|**Field**|	**`main.o`**|	**`add.o`**|
|:-|:-|:-|
|Symbol table index|	`4`|	`3`|
|`st_name`|	`0x0F`|	`0x09`|
|Referenced string|	`_Z3addii`|	`_Z3addii`|
|Binding|	`GLOBAL`|	`GLOBAL`|
|Section index|	`UND`|	`1`|
||||  
  
```mermaid 
flowchart TD
    subgraph M["main.o"]
        A[".symtab — Entry 4"]
        B["st_name = 0x0F"]
        C[".strtab at offset 0x0F"]
        D["_Z3addii"]

        A --> B --> C --> D
    end

    subgraph N["add.o"]
        E[".symtab — Entry 3"]
        F["st_name = 0x09"]
        G[".strtab at offset 0x09"]
        H["_Z3addii"]

        E --> F --> G --> H
    end

    D <-->|"Matching symbol names"| H
```  
  
Neither the symbol table indices nor the string table offsets need to match between object files. They are meaningful with their respaective files.  
  
The linker resolves our undefined symbol by finding an eligible definition with the matching symbol name.  
  
### 1.6.6 — Examining the raw contents of a string table  
So far, we've examined a human-readable representation of our string tables. We can also inspect their actual binary contents.  
  
|**Option**|	**Long form**|	**Description**|
|:-|:-|:-|
|`-p`|	`--string-dump`|	Displays printable strings within a specified section.|
|`-x`|	`--hex-dump`|	Displays the contents of a specified section in hexadecimal.|
||||  
  
**Execute:**
```Bash
readelf -x .strtab build/main.o
readelf -x .strtab build/add.o
```  
  
**Output(main.o):**
```text
Hex dump of section '.strtab':
  0x00000000 006d6169 6e2e6370 70006d61 696e005f .main.cpp.main._
  0x00000010 5a336164 64696900                   Z3addii.
```  
  
**Output(add.o):**
```text
Hex dump of section '.strtab':
  0x00000000 00616464 2e637070 005f5a33 61646469 .add.cpp._Z3addi
  0x00000010 6900 
```  
  
This will allow us to examine the individual characters, their byte offsets, and the null terminators.  
  
We've now encountered three different kinds of offsets, and it's worth keeping their purposes distinct:  
  
|Structure member|	What it references|
|:-|:-|
|`r_offset`| A location requiring relocation within the target section of a relocatable object file.|
|`r_info` (upper 32 bits)|	An entry index within the associated symbol table.|
|`st_name`|	A byte offset within the associated string table.|
|||  
  
These form the chain of references that allows the linker to connect an unresolved machine instruction to its corresponding symbol definition.  
