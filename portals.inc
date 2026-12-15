; ===================================================================
; File: portals.inc
; Bottle Collectibles (128..131) & Portal Portals (161)
; ===================================================================

PORTAL_ENTRY_SIZE:  equ   9

; Offsets within each 9-byte portal entry
PRT_BOTTLE_ID:      equ   0         ; db: 128..131
PRT_PORTAL_COL:     equ   1         ; db: 0..127
PRT_PORTAL_ROW:     equ   2         ; db: 0..14
PRT_DEST_X:         equ   3         ; dw: 16-bit target World X
PRT_DEST_Y:         equ   5         ; dw: 16-bit target World Y
PRT_ACTIVE:         equ   7         ; db: 0 = locked, 1 = spawned

; ===================================================================
; Init_World_Portals
; Input: HL = Pointer to world_XX_portals (from InitWorldData)
; Sets current_portal_ptr and syncs map tiles with PRT_ACTIVE state
; so unlocked portals persist across life-loss respawns.
; ===================================================================
Init_World_Portals:
    push ix

    xor  a
    ld (portal_anim_frame), a

    ld   (current_portal_ptr), hl
    push hl
    pop  ix                     ; IX = current_portal_ptr

.init_prt_loop:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    jr   z, .done_init_portals

    ; Keep portalTile (161) if already unlocked, otherwise skyTile (100)
    ld   a, (ix + PRT_ACTIVE)
    or   a
    jr   nz, .keep_open_portal

    ld   a, (current_sky_tile)
    jr   .apply_portal_tile

.keep_open_portal:
    ld   a, portalTile

.apply_portal_tile:
    ld   c, (ix + PRT_PORTAL_COL)
    ld   e, (ix + PRT_PORTAL_ROW)
    call Set_Map_Tile_At_Col_Row

    lea  ix, ix + PORTAL_ENTRY_SIZE
    jr   .init_prt_loop

.done_init_portals:
    pop  ix
    ret

Reset_World_Portals:
    push ix
    push hl
    pop  ix

.reset_prt_loop:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    jr   z, .done_reset_portals

    ld   (ix + PRT_ACTIVE), 0

    lea  ix, ix + PORTAL_ENTRY_SIZE
    jr   .reset_prt_loop

.done_reset_portals:
    pop  ix
    ret

; ===================================================================
; Check_Bottle_Collection
; Checks if player's center overlaps Green (128), Yellow (129),
; Blue (130), or Purple (131) bottle tiles.
; ===================================================================
Check_Bottle_Collection:
    ; 1. Compute Center X & Center Y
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
    call get_tile_at_coords     ; Returns Tile ID in A

    ; Check if A is in range 128..131 (greenBottleTile..purpleBottleTile)
    cp   greenBottleTile        ; 128
    ret  c                      ; < 128 -> not a bottle
    cp   purpleBottleTile + 1   ; 132
    ret  nc                     ; >= 132 -> not a bottle

    push af                     ; Save collected Bottle Tile ID (128..131)

    ; 3. Calculate Grid Row E (Center Y / 16)
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    srl  a
    srl  a
    srl  a
    srl  a
    ld   e, a                   ; E = Grid Row (0..14)

    ; 4. Calculate Grid Column C (Center X / 16)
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
    ld   c, l                   ; C = Grid Column (0..127)

    ; 5. Erase bottle tile from Level1_MapData (replace with skyTile 100)
    ld   a, (current_sky_tile)
    call Set_Map_Tile_At_Col_Row

    call Queue_Tile_Redraw

    call playLaser

    ; 7. Find matching bottle in current_portal_ptr and spawn its Portal (161)
    pop  af                     ; Restore Bottle Tile ID (128..131)
    ld   b, a                   ; B = Target Bottle ID

    ld   ix, (current_portal_ptr)

.find_bottle_portal:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    ret  z                      ; End of list

    cp   b
    jr   z, .spawn_portal

    ld   de, PORTAL_ENTRY_SIZE
    add  ix, de
    jr   .find_bottle_portal

.spawn_portal:
    ld   (ix + PRT_ACTIVE), 1   ; Mark portal active

    ld   a, 2
    ld   (hud_dirty), a          ; Trigger 2-frame HUD sync for both double buffers

    ld   c, (ix + PRT_PORTAL_COL)
    ld   e, (ix + PRT_PORTAL_ROW)
    ld   a, portalTile            ; 161
    call Set_Map_Tile_At_Col_Row
    call Queue_Tile_Redraw
    ret

; ===================================================================
; Check_Portal_Collision
; Checks if player touches an open Portal tile (161) and teleports him.
; ===================================================================
Check_Portal_Collision:
    ; Decrement cooldown timer if active
    ld   a, (portal_cooldown)
    or   a
    jr   z, .check_portal_tile
    dec  a
    ld   (portal_cooldown), a
    ret

.check_portal_tile:
    ; 1. Compute Center X & Center Y
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    push hl                     ; Save Center X

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl                 ; DE = Center Y
    pop  hl                     ; HL = Center X

    call get_tile_at_coords
    cp   portalTile               ; 161
    ret  nz                     ; Not touching a portal

    ; 2. Compute Player's Grid Row E & Column C to identify which portal this is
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
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   c, l                   ; C = Grid Column (0..127)

    ; 3. Look up matching active portal entry in current_portal_ptr
    ld   ix, (current_portal_ptr)

.match_portal_loop:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    ret  z

    ld   a, (ix + PRT_ACTIVE)
    or   a
    jr   z, .next_portal_entry

    ld   a, (ix + PRT_PORTAL_COL)
    cp   c
    jr   nz, .next_portal_entry

    ld   a, (ix + PRT_PORTAL_ROW)
    cp   e
    jr   z, .teleport_player

.next_portal_entry:
    lea  ix, ix + PORTAL_ENTRY_SIZE
    jr   .match_portal_loop

.teleport_player:
    ; Load 16-bit Dest X -> 24-bit player_x
    ld   de, 0
    ld   e, (ix + PRT_DEST_X)
    ld   d, (ix + PRT_DEST_X + 1)
    ld   (player_x), de

    ; Load 16-bit Dest Y -> 24-bit player_y
    ld   de, 0
    ld   e, (ix + PRT_DEST_Y)
    ld   d, (ix + PRT_DEST_Y + 1)
    ld   (player_y), de

    ; Reset vertical velocity & fall tracker so teleporting never causes fall damage
    xor  a
    ld   (PlayerYVel), a
    ld   hl, 0
    ld   (fall_start_y), hl

    ; Set 30-frame (0.5 sec) cooldown and play teleport SFX
    ld   a, 30
    ld   (portal_cooldown), a
    call playPorting

    ; Smooth black curtain transition & force full map/HUD seed at destination
    ld   hl, Trans_Teleport_String
    ld   c, 6
    ld   b, transition_duration                  ; ~0.65s transition hold
    call Screen_Transition

    ld   a, 2
    ld   (map_dirty), a
    ld   (hud_dirty), a
    ld   hl, $FFFFFF
    ld   (Last_CamX_Pixels), hl
    ret

; ===================================================================
; Helper: Set_Map_Tile_At_Col_Row
; Writes Tile ID in A into Level1_MapData at Column C (0..127), Row E (0..14)
; ===================================================================
Set_Map_Tile_At_Col_Row:
    push af
    push bc
    push de
    push hl

    push af                     ; Save Tile ID to write

    ; HL = Row * 128
    or   a
    sbc  hl, hl
    ld   l, e
    add  hl, hl                 ; * 2
    add  hl, hl                 ; * 4
    add  hl, hl                 ; * 8
    add  hl, hl                 ; * 16
    add  hl, hl                 ; * 32
    add  hl, hl                 ; * 64
    add  hl, hl                 ; * 128

    ld   e, c
    ld   d, 0
    add  hl, de                 ; HL = (Row * 128) + Col

    ld   de, Active_MapData
    add  hl, de

    pop  af                     ; Restore Tile ID
    ld   (hl), a

    pop  hl
    pop  de
    pop  bc
    pop  af
    ret

; =========================================================================
; Update_Portal_Animation
; Alternates spawned portal tiles on screen between portalTile (161) and
; portalTile2 (184) via Queue_Tile_Redraw, leaving Active_MapData as 161.
; =========================================================================
Update_Portal_Animation:
    ld   a, (portal_anim_frame)
    xor  1
    ld   (portal_anim_frame), a

    ld   hl, (current_portal_ptr)
    ld   a, h
    or   l
    ret  z

    push ix
    push hl
    pop  ix

.anim_portal_loop:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    jr   z, .anim_portal_done

    ; Only animate portals that have been unlocked (PRT_ACTIVE == 1)
    ld   a, (ix + PRT_ACTIVE)
    cp   1
    jr   nz, .anim_next_portal

    ld   c, (ix + PRT_PORTAL_COL)
    ld   e, (ix + PRT_PORTAL_ROW)
    ld   a, (portal_anim_frame)
    or   a
    ld   a, portalTile
    jr   z, .queue_portal_frame
    ld   a, portalTile2

.queue_portal_frame:
    call Queue_Tile_Redraw

.anim_next_portal:
    lea  ix, ix + PORTAL_ENTRY_SIZE
    jr   .anim_portal_loop

.anim_portal_done:
    pop  ix
    ret