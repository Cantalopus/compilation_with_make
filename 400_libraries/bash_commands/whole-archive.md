# --whole-archive(-Wl,--whole-archive...)  
  
Example:
```Bash
g++ build/main.o \
    -Wl,--whole-archive \
    build/libnumbers.a \
    -Wl,--no-whole-archive \
    -o build/whole
```