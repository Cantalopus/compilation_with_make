# Command Quick Reference
|Command|	Purpose|
|:---|:---|
|g++ -c `file.cpp` -o `file.o`	|Compile to object file|
|ar rcs `libname.a` `a.o` `b.o` |Create/update static archive|
|ar t `libname.a`	|List archive members|
|ar tv `libname.a` |Verbose archive listing|
|ar x `libname.a`	|Extract archive members|
|nm `libname.a`	    |          inspect -symtab symbols|
|nm -C `libname.a`	|Demangle, inspect -symtab symbols|
|nm -D `libname.a`	|          inspect -dynsym symbols|
|nm -DC `libname.a`	|Demangle, inspect -dynsym symbols|
|nm -s -C `libname.a`	|Inspect archive symbol index|
|g++ `main.o` `libname.a` -o `main`	|Link against static library|
|-Wl,-Map=main.map	|Generate linker map|
|-Wl,--start-group \<`libs...`\> -Wl,--end-group	|Repeatedly search archive group|
|-Wl,--whole-archive	|Include all archive members|
|-Wl,--no-whole-archive	|Restore normal archive selection|
|size \<`executable`\>	|Inspect executable section sizes|