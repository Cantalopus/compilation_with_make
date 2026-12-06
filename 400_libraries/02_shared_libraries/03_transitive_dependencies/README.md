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