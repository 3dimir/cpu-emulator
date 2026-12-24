copy 15 r4
leftShift 5 r4
copy -7 r2
store r2 r4
copy r4 r6
add 1 r6
copy 11 r7
store r7 r6
copy r4 r5
load 0 r5
syscall 5
copy r4 r8
load 1 r8
syscall 8
copy r4 r9
copy 1 r10
load r10 r9
syscall 9
halt
