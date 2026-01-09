    lw  0 1 0       ; MISS → loads block [0,1] into way 0 (set 0)
    lw  0 1 2       ; MISS → loads block [2,3] into way 1 (set 0)
    lw  0 1 0       ; HIT → accesses block [0,1], should update lruLabel
    lw  0 1 4       ; MISS → loads block [4,5], should evict block [2,3]
    lw  0 1 2       ; MISS (Expected!) → [2,3] should have been evicted
    halt