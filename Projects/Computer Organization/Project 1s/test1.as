        lw      0       1       five    
        lw      0       2       hi
        lw      0       3       new
        beq     0       0       0
        jalr    3       4       
        beq     4       3       1
end     halt
        beq     1       2       0
        sw      0       4       20
        beq     4       3       end       
five    .fill   1
hi      .fill   1
new     .fill   5
