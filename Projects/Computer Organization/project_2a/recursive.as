            lw          0       1       n           //r1 = n
            lw			0		2		r           //r2 = r
            lw          0       4       Faddr       //r4 holds address of start
            jalr        4       7                   //branch to start, r7 = PC + 1
            halt
start       lw          0       6       pos1        //r6 = 1
            sw          5       7       Stack       //store return address on stack
            add         5       6       5           //increment stack ptr
            sw          5       1       Stack       //store n on stack
            add         5       6       5           //increment stack ptr
            sw          5       2       Stack       //store r on stack
            add         5       6       5           //increment stack ptr
            beq         2       0       ret         //go to ret if r == 0;
            beq         1       2       ret         //go to ret if r == n;
            lw          0       6       neg1        //r6 = -1
            add         1       6       1           //r1 = n - 1
            lw          0       4       Faddr       //r4 holds address of start
            jalr        4       7                   //branch to start, r7 = PC + 1      
            lw          0       6       pos1        //r6 = 1
            sw          5       3       Stack       //store r3(return value) on the stack      
            add         5       6       5           //increment stack ptr
            lw          0       6       neg1        //r6 = -1
            add         2       6       2           //r2 = r - 1
            lw          0       4       Faddr       //r4 holds address of start
            jalr        4       7                   //branch to start, r7 = PC + 1                     
            lw          0       6       neg1        //r6 = -1     
            add         5       6       5           //decrement stack ptr
            lw          5       4       Stack       //recover return value of combination(n-1,r)
            add         3       4       3           //r3 = combination(n-1,r) + combination(n-1,r-1)
            beq         0       0       end         //go to end
ret         lw          0       3       pos1        //r3 = 1
end         lw          0       6       neg1        //r6 = -1
            add         5       6       5           //decrement stack ptr
            lw          5       2       Stack       //recover original r from stack
            add         5       6       5           //decrement stack ptr
            lw          5       1       Stack       //recover original n from stack
            add         5       6       5           //decrement stack ptr
            lw          5       7       Stack       //recover original return address from stack
            jalr        7       6                   //return to caller
n           .fill       7
r           .fill       3
Faddr       .fill       start
pos1         .fill       1
neg1         .fill       -1
