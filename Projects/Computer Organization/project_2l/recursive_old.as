                lw          0       0       zero
                lw          0       5       zero
                lw          0       1       n
                lw			0		2		r
                lw          0       4       Faddr        load function address
                jalr        4       7                    call function
c                halt
Faddr           lw          0       6       one         r6 = 1
                sw          5       7       Stack       stores return address on the stack
                add         5       6       5           increments stack ptr 
                sw          5       1       Stack       stores n on stack
                add         5       6       5           increments stack ptr 
                sw          5       2       Stack       stores r on stack
                beq         2       0       ret_one     r == 0
                beq         1       2       ret_one     n == r
                lw          0       6       neg_one
                add         1       6       1           n-1
                lw          0       4       Faddr
                jalr        4       7                   recursive call with (n-1, r)
                sw          5       3       Stack       store the return value of combination(n-1, r) on stack
                lw          0       6       one         r6 = 1
                add         5       6       5           increments stack ptr
                lw          0       6       neg_one
                add         2       6       2           r-1
                lw          0       4       Faddr
                jalr        4       7                   recursive call with (n-1, r-1)                
                lw          0       6       neg_one     r6  = -1
                add         5       6       5           decrement stack ptr
                lw          5       4       Stack       r4 = combination(n-1, r) output
                add         3       4       3           r3 = combination(n-1, r-1) + combination(n-1, r)
                beq         0       0       end         skip r3 = 1 (base case)
ret_one         lw          0       3       one
end             lw          0       6       neg_one
                add         5       6       5          decrements stack ptr 
                lw          5       2       Stack      recover original r
                add         5       6       5          decrements stack ptr 
                lw          5       1       Stack      recover original n 
                add         5       6       5          decrements stack ptr 
                lw          5       7       Stack      recover original return address
                jalr        7       6       
n               .fill       7
r		        .fill		3
zero            .fill       0
one             .fill       1
neg_one         .fill       -1
