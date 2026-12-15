; ====================================================
; Check_xlife_Collection
; Probes center of player sprite for extra life collision
; ====================================================
Check_xlife_Collection:
    ; 1. Compute Center X (player_x + 8) & Center Y (player_y + 8)
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    push hl                     ; Save Center X

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl                 ; DE = Center Y
    pop  hl                     ; HL = Center X

    ; 2. Fetch Tile ID under player center
    call get_tile_at_coords
    cp   playerTile             ; 145
    ret  nz                     ; Exit if not touching extra life tile

    ; 3. Calculate Grid Row E (0..14) & Grid Column C (0..127)
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    srl  a
    srl  a
    srl  a
    srl  a
    ld   e, a                   ; E = Grid Row (0..14)

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    srl  h                      ; Full 24-bit divide by 16 (preserves cols >= 16)
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   c, l                   ; C = Grid Column (0..127)

    ; 4. Erase tile from Active_MapData & sync both double buffers
    call Remove_Tile_At_Player
    
    call Queue_Tile_Redraw

    ; 5. Increment lives up to MAX_LIVES (6)
    ld   a, (player_lives_rem)
    cp   MAX_LIVES
    jr   nc, .skip_inc_life
    inc  a
    ld   (player_lives_rem), a
.skip_inc_life:

    ; Play SFX
    call playCoin
    ret