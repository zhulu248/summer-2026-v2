        sw  0   1   one
        sw  0   2   neg_one
        beq 1   2   next
next    halt
one     .fill  1
neg_one .fill   -1