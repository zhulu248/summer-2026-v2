        lw      0       1       mcand    
        lw      0       2       mplier  //never modify r2 (only modify r1)
        lw      0       4       one
        add     0       0       3
loop    lw      0       7       check   //load check from memory
        nor     7       7       5
        nor     2       2       6
        nor     5       6       7
if      beq     0       7       stop       
        nor     2       2       5       //apply nor(mplier, mplier)    store in r5
        nor     4       4       6       //apply nor(r4, r4)            store in r6
        nor     5       6       7       //apply and(mplier, mask)      store in r7 (note r5 and r6 are free now)
        beq     0       7       skip    //if the AND is a 0            don't add anything to r3 (r7 is free now)
        add     1       3       3       //if the AND is a 1            add the shifted mcand to the sum in r3
skip    add     4       4       4       //shift mask to the left by 1
        add     1       1       1       //shift mcand so we know what to add to the sum for the next iteration
        lw      0       7       check  
        add     7       7       7 
        sw      0       7       check
end     beq     0       0       loop    
stop    halt
mcand   .fill   6203
mplier  .fill   1429
one     .fill   1
check   .fill   65535