# Map(-Wl,-Map=build/main.map)  
  
Example:
```Bash
g++ build/main.o build/libnumbers.a \ 
-Wl,-Map=build/main.map -o build/main
```