copy 10 r1
multiply r1 r1
multiply 10 r1
syscall 1
copy r1 r2
subtract 1 r2
syscall 2
copy 1 r3
leftShift 15 r3
leftShift 5 r3
syscall 3
copy 9 r4
multiply 5 r4
copy 10 r5
leftShift 3 r5
add r4 r5
subtract -2 r5
syscall 5
halt
