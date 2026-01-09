        sw     0    2   eight
        sw     0    1   one
loop    add    1    1   1
        sw     0    1   store
        lw     0    3   store
        beq    3    2   end
        beq    0    0   loop
end     halt
eight   .fill   8
one     .fill   1
store   .fill   0