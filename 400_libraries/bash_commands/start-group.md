# start-group(-Wl,--start-group \<libs...\> -Wl,--end-group) 
  
Example:
```Bash
g++ build/main.o \
    -Wl,--start-group \
    build/libarithmetic.a \
    build/liboperations.a \
    -Wl,--end-group \
    -o build/circular_d
```  
  
The important difference between grouping and manually repeating libraries is that the linker determines when another search is necessary.