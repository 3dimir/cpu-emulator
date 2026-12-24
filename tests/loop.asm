copy 0 r1
copy 1 r2
add r2 r1
add 1 r2
compare 10 r2
ble -4
syscall 1
copy 5 r4
syscall 4
subtract 1 r4
compare 0 r4
bgt -4
halt
