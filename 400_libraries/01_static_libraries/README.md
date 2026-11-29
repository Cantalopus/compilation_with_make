# Static Library

```Mermaid
flowchart TB
    subgraph SOURCE["1. SOURCE FILES"]
        direction LR
        A["add.cpp"]
        B["subtract.cpp"]
        C["multiply.cpp"]
        D["main.cpp"]
    end

    subgraph COMPILE["2. COMPILATION"]
        direction LR
        AO["add.o"]
        BO["subtract.o"]
        CO["multiply.o"]
        DO["main.o"]
    end

    A --> AO
    B --> BO
    C --> CO
    D --> DO

    subgraph ARCHIVE["3. STATIC LIBRARY CONSTRUCTION"]
        direction TB
        AR["ar rcs"]
        LIB["libnumbers.a"]
        IDX["Archive symbol index"]
        AO --> AR
        BO --> AR
        CO --> AR
        AR --> LIB
        LIB --- IDX
    end

    subgraph LINK["4. STATIC LINKING"]
        direction TB
        L["Linker (ld)"]
        DO --> L
        LIB --> L

        L --> SELECT["Select required archive members"]
        SELECT --> RESOLVE["Resolve symbol references"]
        RESOLVE --> CHECK{"Unresolved references?"}
        CHECK -->|"Yes: search available inputs"| SELECT
        CHECK -->|"No"| EXE["Executable"]
    end

    subgraph RUNTIME["5. RUNTIME"]
        direction TB
        RUN["Execute program"]
        RESULT["Required library code is already incorporated"]
        EXE --> RUN
        RUN --> RESULT
    end

    classDef source fill:#64748b20,stroke:#64748b
    classDef object fill:#2563eb18,stroke:#2563eb
    classDef archive fill:#16a34a18,stroke:#16a34a
    classDef linker fill:#d9770618,stroke:#d97706
    classDef output fill:#16a34a25,stroke:#16a34a,stroke-width:2px

    class A,B,C,D source
    class AO,BO,CO,DO object
    class AR,LIB,IDX archive
    class L,SELECT,RESOLVE,CHECK linker
    class EXE,RUN,RESULT output
```
# Additional Concepts
```Mermaid

flowchart TD
    A["main.o"] --> B["Undefined reference: add()"]
    B --> C["Search libnumbers.a"]
    C --> D["Extract add.o"]
    D --> E["add.o defines add() and square()"]
    E --> F{"Does add.o introduce more undefined symbols?"}
    F -->|"Yes: multiply()"| G["Search archive for multiply()"]
    G --> H["Extract multiply.o"]
    H --> I["Resolve multiply()"]
    F -->|"No"| J["Continue linking"]
    I --> J
    J --> K["All required symbols resolved"]
    K --> L["Executable"]

    M["subtract.o"] -.->|"Not required"| N["Remains in archive"]

    classDef good fill:#16a34a18,stroke:#16a34a
    classDef unused fill:#64748b18,stroke:#64748b
    classDef decision fill:#d9770618,stroke:#d97706

    class D,H,K,L good
    class M,N unused
    class F decision

```