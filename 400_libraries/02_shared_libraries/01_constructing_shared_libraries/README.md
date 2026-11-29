|Symbol table	|Purpose|
|:-|:-|
|.symtab|	General symbol information, including local and internal symbols|
```Bash
nm build/libnumbers.so
```
---
|||
|:-|:-|
|.dynsym|	Symbols needed for dynamic linking, including exported definitions and imported references|
```Bash
nm -D build/libnumbers.so
```
---
```Mermaid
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