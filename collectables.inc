; =========================================================================
; File: collectables.inc
; Description: Coin pickup detection, 12-frame coin animation ticker, and
;              fruit bonus item collection.
; =========================================================================

; =========================================================================
; Check_Coin_Collection
; Probes player center for coinTile (32), removes it from Active_MapData,
; queues a retained tile redraw, updates counters/score, and plays SFX.
; =========================================================================
Check_Coin_Collection:
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    push hl

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl
    pop  hl

    call get_tile_at_coords
    cp   coinTile
    ret  nz

    ; Grid Row E (Center Y / 16)
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    srl  a
    srl  a
    srl  a
    srl  a
    ld   e, a

    ; Grid Column C (Center X / 16)
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   c, l

    call Remove_Tile_At_Player
    call Queue_Tile_Redraw

    ld   a, (world_coins_collected)
    inc  a
    ld   (world_coins_collected), a

    ld   a, (player_coins)
    inc  a
    ld   (player_coins), a

    ld   hl, (player_score)
    ld   bc, 5
    add  hl, bc
    ld   (player_score), hl

    call playCoin
    ret

; =========================================================================
; Update_Coin_Animation
; Advances coin_frame_index (0..11) every coin_anim_speed frames and sets
; coin_anim_ticked = 1 when the frame changes.
; =========================================================================
Update_Coin_Animation:
    xor  a
    ld   (coin_anim_ticked), a

    ld   a, (coin_anim_timer)
    inc  a
    ld   (coin_anim_timer), a

    ld   b, a
    ld   a, (coin_anim_speed)
    cp   b
    ret  nz

    xor  a
    ld   (coin_anim_timer), a

    ld   a, (coin_frame_index)
    inc  a
    cp   12
    jr   c, .save_frame
    xor  a

.save_frame:
    ld   (coin_frame_index), a
    ld   a, 1
    ld   (coin_anim_ticked), a
    ld   a, 2
    ld   (coin_dirty), a
    call Update_Portal_Animation
    ret

; =========================================================================
; Check_Fruit_Collection
; Probes player center for bonus fruit tiles (149..160), awards variable
; points from Fruit_Score_Table, and queues a tile redraw.
; =========================================================================
Check_Fruit_Collection:
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    push hl

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl
    pop  hl

    call get_tile_at_coords

    cp   greenAppleTile
    ret  c
    cp   redGrapesTile + 1
    ret  nc

    push af

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    srl  a
    srl  a
    srl  a
    srl  a
    ld   e, a

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   c, l

    call Remove_Tile_At_Player
    call Queue_Tile_Redraw

    pop  af
    sub  greenAppleTile
    ld   de, 0
    ld   e, a
    ld   hl, Fruit_Score_Table
    add  hl, de
    ld   bc, 0
    ld   c, (hl)
    ld   hl, (player_score)
    add  hl, bc
    ld   (player_score), hl

    call playCoin
    ret