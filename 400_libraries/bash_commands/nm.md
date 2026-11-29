# Name(nm)

### Example:
```Bash
nm -s -C build/libnumbers.a
```
|Command: |Meaning: | Behavior: |
|:--------|:--------|:--------|
| `-C` |decode|demangle processed symbo names|
| `-g` |symbol|	Display external symbols only|
| `-u` |symbol| Display undefined symbols only|
| `-U` |symbol|	Display defined symbols only|
| `-D` |symbol|	Display dynamic symbols|
| `-s` |symbol| write or update the archives symbol index.|
| `-S` |symbol| Display symbol sizes|
| `-n` |symbol| Sort numerically by symbol value|
| `-s` |symbol| Display archive symbol index|
| `-A` |symbol|	Prefix each symbol with its filename|

## nm --help
```text
Usage: nm [option(s)] [file(s)]
 List symbols in [file(s)] (a.out by default).
 The options are:
  -a, --debug-syms       Display debugger-only symbols
  -A, --print-file-name  Print name of the input file before every symbol
  -B                     Same as --format=bsd
  -C, --demangle[=STYLE] Decode mangled/processed symbol names
                           STYLE can be "none", "auto", "gnu-v3", "java",
                           "gnat", "dlang", "rust"
      --no-demangle      Do not demangle low-level symbol names
      --recurse-limit    Enable a demangling recursion limit.  (default)
      --no-recurse-limit Disable a demangling recursion limit.
  -D, --dynamic          Display dynamic symbols instead of normal symbols
      --defined-only     Display only defined symbols
  -e                     (ignored)
  -f, --format=FORMAT    Use the output format FORMAT.  FORMAT can be `bsd',
                           `sysv', `posix' or 'just-symbols'.
                           The default is `bsd'
  -g, --extern-only      Display only external symbols
    --ifunc-chars=CHARS  Characters to use when displaying ifunc symbols
  -j, --just-symbols     Same as --format=just-symbols
  -l, --line-numbers     Use debugging information to find a filename and
                           line number for each symbol
  -n, --numeric-sort     Sort symbols numerically by address
  -o                     Same as -A
  -p, --no-sort          Do not sort the symbols
  -P, --portability      Same as --format=posix
  -r, --reverse-sort     Reverse the sense of the sort
      --plugin NAME      Load the specified plugin
  -S, --print-size       Print size of defined symbols
  -s, --print-armap      Include index for symbols from archive members
      --quiet            Suppress "no symbols" diagnostic
      --size-sort        Sort symbols by size
      --special-syms     Include special symbols in the output
      --synthetic        Display synthetic symbols as well
  -t, --radix=RADIX      Use RADIX for printing symbol values
      --target=BFDNAME   Specify the target object format as BFDNAME
  -u, --undefined-only   Display only undefined symbols
  -U {d|s|i|x|e|h}       Specify how to treat UTF-8 encoded unicode characters
      --unicode={default|show|invalid|hex|escape|highlight}
      --with-symbol-versions  Display version strings after symbol names
  -X 32_64               (ignored)
  @FILE                  Read options from FILE
  -h, --help             Display this information
  -V, --version          Display this program's version number
nm: supported targets: elf64-x86-64 elf32-i386 elf32-iamcu elf32-x86-64 pei-i386 pe-x86-64 pei-x86-64 elf64-l1om elf64-k1om elf64-little elf64-big elf32-little elf32-big pe-bigobj-x86-64 pe-i386 srec symbolsrec verilog tekhex binary ihex plugin
Report bugs to <https://sourceware.org/bugzilla/>.
```  
  
### Legend:
```text
0000000000001143 T add(int, int)
└──────────────┘ │ └───────────┘
   Symbol value  │  Symbol name
                 │
             Symbol type
```
- Uppercase indicates a global (external) symbol.
- Lowercase indicates a local symbol.  
  
---
## Common ELF sections
### T / t
#### .text

Executable machine instructions

Function definitions  
  
---
### D / d
#### .data

#### Initialized writable data
```C
int number = 25;

static int another_number = 50;
```
Expected symbols:
```text
0000000000000000 D number
0000000000000004 d another_number
```
---  
  
Global and static variables
### R / r
#### .rodata

Read-only data

Constants and string literals  
```C
const int number = 25;

extern const int another_number = 50;
```
Expected symbols:
```text
0000000000000000 r number
0000000000000004 R another_number
```
---
### B / b
#### .bss

Zero-initialized storage  
  
Global and static variables  
```C
int number;

static int another_number;

int third_number = 0;
```
Expected symbols:
```text
0000000000000004 b another_number
0000000000000000 B number
0000000000000008 B third_number
```
  
---
### U
#### Undefined

A reference to a symbol whose definition is not contained within this file.

Not a section of its own.  
```C
extern int number;

int get_number()
{
    return number;
}
```
Expected symbols:
```text
0000000000000000 T get_number()
                 U number
```
---
### T / t — Text
The text section generally contains executable machine instructions.