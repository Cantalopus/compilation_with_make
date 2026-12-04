
---
#### Command:
```Bash
nm -C build/libnumbers.so
```
#### Output:
```Bash
0000000000003e90 d _DYNAMIC
0000000000004000 d _GLOBAL_OFFSET_TABLE_
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
0000000000001127 T multiply(int, int)
0000000000001111 T subtract(int, int)
00000000000020f0 r __FRAME_END__
0000000000002000 r __GNU_EH_FRAME_HDR
0000000000004020 d __TMC_END__
                 w __cxa_finalize
00000000000010b0 t __do_global_dtors_aux
0000000000003e88 d __do_global_dtors_aux_fini_array_entry
0000000000004018 d __dso_handle
0000000000003e80 d __frame_dummy_init_array_entry
                 w __gmon_start__
0000000000001140 t _fini
0000000000001000 t _init
0000000000004020 b completed.0
0000000000001040 t deregister_tm_clones
00000000000010f0 t frame_dummy
0000000000001070 t register_tm_clones
```
---
#### Command:
```Bash
nm -DC build/libnumbers.so
```
#### Output:
```Bash
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
0000000000001127 T multiply(int, int)
0000000000001111 T subtract(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```
---
#### Command:
```Bash
readelf -sW build/libnumbers.so
```
#### Output:
```Bash

Symbol table '.dynsym' contains 8 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __cxa_finalize
     2: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMCloneTable
     3: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterTMCloneTable
     4: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
     5: 00000000000010f9    24 FUNC    GLOBAL DEFAULT   10 _Z3addii
     6: 0000000000001127    23 FUNC    GLOBAL DEFAULT   10 _Z8multiplyii
     7: 0000000000001111    22 FUNC    GLOBAL DEFAULT   10 _Z8subtractii

Symbol table '.symtab' contains 29 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
     2: 0000000000001040     0 FUNC    LOCAL  DEFAULT   10 deregister_tm_clones
     3: 0000000000001070     0 FUNC    LOCAL  DEFAULT   10 register_tm_clones
     4: 00000000000010b0     0 FUNC    LOCAL  DEFAULT   10 __do_global_dtors_aux
     5: 0000000000004020     1 OBJECT  LOCAL  DEFAULT   20 completed.0
     6: 0000000000003e88     0 OBJECT  LOCAL  DEFAULT   15 __do_global_dtors_aux_fini_array_entry
     7: 00000000000010f0     0 FUNC    LOCAL  DEFAULT   10 frame_dummy
     8: 0000000000003e80     0 OBJECT  LOCAL  DEFAULT   14 __frame_dummy_init_array_entry
     9: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS add.cpp
    10: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS subtract.cpp
    11: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS multiply.cpp
    12: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
    13: 00000000000020f0     0 OBJECT  LOCAL  DEFAULT   13 __FRAME_END__
    14: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS 
    15: 0000000000003e90     0 OBJECT  LOCAL  DEFAULT   16 _DYNAMIC
    16: 0000000000004020     0 OBJECT  LOCAL  DEFAULT   19 __TMC_END__
    17: 0000000000004018     0 OBJECT  LOCAL  DEFAULT   19 __dso_handle
    18: 0000000000001000     0 FUNC    LOCAL  DEFAULT    7 _init
    19: 0000000000002000     0 NOTYPE  LOCAL  DEFAULT   12 __GNU_EH_FRAME_HDR
    20: 0000000000001140     0 FUNC    LOCAL  DEFAULT   11 _fini
    21: 0000000000004000     0 OBJECT  LOCAL  DEFAULT   18 _GLOBAL_OFFSET_TABLE_
    22: 00000000000010f9    24 FUNC    GLOBAL DEFAULT   10 _Z3addii
    23: 0000000000001127    23 FUNC    GLOBAL DEFAULT   10 _Z8multiplyii
    24: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __cxa_finalize
    25: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMCloneTable
    26: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterTMCloneTable
    27: 0000000000001111    22 FUNC    GLOBAL DEFAULT   10 _Z8subtractii
    28: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
```
---
#### Command:
```Bash
nm -DC build/libnumbers.so
```
#### Output:
```Bash
                 w _ITM_deregisterTMCloneTable
                 w _ITM_registerTMCloneTable
00000000000010f9 T add(int, int)
0000000000001127 T multiply(int, int)
0000000000001111 T subtract(int, int)
                 w __cxa_finalize
                 w __gmon_start__
```
---
#### Command:
```Bash
readelf --dyn-syms -W build/libnumbers.so
```
#### Output:
```Bash
Symbol table '.dynsym' contains 8 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __cxa_finalize
     2: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMC[...]
     3: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterT[...]
     4: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
     5: 00000000000010f9    24 FUNC    GLOBAL DEFAULT   10 _Z3addii
     6: 0000000000001127    23 FUNC    GLOBAL DEFAULT   10 _Z8multiplyii
     7: 0000000000001111    22 FUNC    GLOBAL DEFAULT   10 _Z8subtractii

Symbol table '.symtab' contains 29 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
     2: 0000000000001040     0 FUNC    LOCAL  DEFAULT   10 deregister_tm_clones
     3: 0000000000001070     0 FUNC    LOCAL  DEFAULT   10 register_tm_clones
     4: 00000000000010b0     0 FUNC    LOCAL  DEFAULT   10 __do_global_dtors_aux
     5: 0000000000004020     1 OBJECT  LOCAL  DEFAULT   20 completed.0
     6: 0000000000003e88     0 OBJECT  LOCAL  DEFAULT   15 __do_global_dtor[...]
     7: 00000000000010f0     0 FUNC    LOCAL  DEFAULT   10 frame_dummy
     8: 0000000000003e80     0 OBJECT  LOCAL  DEFAULT   14 __frame_dummy_in[...]
     9: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS add.cpp
    10: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS subtract.cpp
    11: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS multiply.cpp
    12: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
    13: 00000000000020f0     0 OBJECT  LOCAL  DEFAULT   13 __FRAME_END__
    14: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS 
    15: 0000000000003e90     0 OBJECT  LOCAL  DEFAULT   16 _DYNAMIC
    16: 0000000000004020     0 OBJECT  LOCAL  DEFAULT   19 __TMC_END__
    17: 0000000000004018     0 OBJECT  LOCAL  DEFAULT   19 __dso_handle
    18: 0000000000001000     0 FUNC    LOCAL  DEFAULT    7 _init
    19: 0000000000002000     0 NOTYPE  LOCAL  DEFAULT   12 __GNU_EH_FRAME_HDR
    20: 0000000000001140     0 FUNC    LOCAL  DEFAULT   11 _fini
    21: 0000000000004000     0 OBJECT  LOCAL  DEFAULT   18 _GLOBAL_OFFSET_TABLE_
    22: 00000000000010f9    24 FUNC    GLOBAL DEFAULT   10 _Z3addii
    23: 0000000000001127    23 FUNC    GLOBAL DEFAULT   10 _Z8multiplyii
    24: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __cxa_finalize
    25: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMC[...]
    26: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterT[...]
    27: 0000000000001111    22 FUNC    GLOBAL DEFAULT   10 _Z8subtractii
    28: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
Contents of the .eh_frame section:


00000000 0000000000000014 00000000 CIE
  Version:               1
  Augmentation:          "zR"
  Code alignment factor: 1
  Data alignment factor: -8
  Return address column: 16
  Augmentation data:     1b
  DW_CFA_def_cfa: r7 (rsp) ofs 8
  DW_CFA_offset: r16 (rip) at cfa-8
  DW_CFA_nop
  DW_CFA_nop

00000018 0000000000000024 0000001c FDE cie=00000000 pc=0000000000001020..0000000000001030
  DW_CFA_def_cfa_offset: 16
  DW_CFA_advance_loc: 6 to 0000000000001026
  DW_CFA_def_cfa_offset: 24
  DW_CFA_advance_loc: 10 to 0000000000001030
  DW_CFA_def_cfa_expression (DW_OP_breg7 (rsp): 8; DW_OP_breg16 (rip): 0; DW_OP_lit15; DW_OP_and; DW_OP_lit10; DW_OP_ge; DW_OP_lit3; DW_OP_shl; DW_OP_plus)
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop

00000040 0000000000000014 00000044 FDE cie=00000000 pc=0000000000001030..0000000000001040
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop

00000058 000000000000001c 0000005c FDE cie=00000000 pc=00000000000010f9..0000000000001111
  DW_CFA_advance_loc: 5 to 00000000000010fe
  DW_CFA_def_cfa_offset: 16
  DW_CFA_offset: r6 (rbp) at cfa-16
  DW_CFA_advance_loc: 3 to 0000000000001101
  DW_CFA_def_cfa_register: r6 (rbp)
  DW_CFA_advance_loc: 15 to 0000000000001110
  DW_CFA_def_cfa: r7 (rsp) ofs 8
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop

00000078 000000000000001c 0000007c FDE cie=00000000 pc=0000000000001111..0000000000001127
  DW_CFA_advance_loc: 5 to 0000000000001116
  DW_CFA_def_cfa_offset: 16
  DW_CFA_offset: r6 (rbp) at cfa-16
  DW_CFA_advance_loc: 3 to 0000000000001119
  DW_CFA_def_cfa_register: r6 (rbp)
  DW_CFA_advance_loc: 13 to 0000000000001126
  DW_CFA_def_cfa: r7 (rsp) ofs 8
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop

00000098 000000000000001c 0000009c FDE cie=00000000 pc=0000000000001127..000000000000113e
  DW_CFA_advance_loc: 5 to 000000000000112c
  DW_CFA_def_cfa_offset: 16
  DW_CFA_offset: r6 (rbp) at cfa-16
  DW_CFA_advance_loc: 3 to 000000000000112f
  DW_CFA_def_cfa_register: r6 (rbp)
  DW_CFA_advance_loc: 14 to 000000000000113d
  DW_CFA_def_cfa: r7 (rsp) ofs 8
  DW_CFA_nop
  DW_CFA_nop
  DW_CFA_nop

000000b8 ZERO terminator
```
---



