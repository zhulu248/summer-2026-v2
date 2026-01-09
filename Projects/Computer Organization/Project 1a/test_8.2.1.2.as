        lw      0 2 VALUE    # R2 ← 42  (constant to store)
        lw      0 1 ADDR     # R1 ← 8   (address to store at)
        sw      1 2 0        # *** store‑miss, write‑allocate ***
        halt
ADDR    .fill   8             # word address 8  (tag=2, offset=0 with blkSize=4)
VALUE   .fill   42            # constant 42
        .fill   0             # padding so that words 8‑11 exist
        .fill   0
        .fill   0
        .fill   0
        .fill   0
        .fill   0