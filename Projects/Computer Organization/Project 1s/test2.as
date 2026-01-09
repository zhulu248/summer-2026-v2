        lw      0       1       five    
        lw      0       2       hi
        nor     1       2       3
        beq     0       3       late
late    add     1       2       3       
        beq     0       0       next
next    noop
        lw      0       3       new
        jalr    3       4
        nor     3       4       6
        sw      0       3       30
        noop
        halt
five    .fill   1
hi      .fill   1
new     .fill   9