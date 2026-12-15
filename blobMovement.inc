;====================================================================
; File: blobMovement.inc
; Description: Proximity-Triggered Multi-Blob AI & Renderer (ADL)
;====================================================================

; ===================================================================
; Init_World_Blobs
; Populates Blob_Pool from World_Blob_Table[current_world_id].
; =================================================================== .next_blob
Init_World_Blobs:
    push ix
    push hl
    ld   ix, Blob_Pool
    ld   b, MAX_BLOBS
    ld   c, BLOB_BASE_SPRITE

.clear_blob_loop:
    ld   (ix + B_ACTIVE), 0
    ld   (ix + B_SPRITE_ID), c
    ld   (ix + B_STATE), BLOB_STATE_IDLE

    ld   de, BLOB_STRUCT_SIZE
    add  ix, de
    inc  c
    djnz .clear_blob_loop

    pop hl
    ld   ix, Blob_Pool
    ld   b, MAX_BLOBS

.spawn_blob_loop:
    ld   a, (hl)
    cp   $FF
    jr   z, .done_init_blobs

    ld   (ix + B_ACTIVE), a
    ld   (ix + B_STATE), BLOB_STATE_IDLE
    inc  hl

    ; Read Spawn World X -> Save to both B_SPAWN_X and B_WORLD_X
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + B_SPAWN_X), de
    ld   (ix + B_WORLD_X), de

    ; Read Spawn World Y -> Save to both B_SPAWN_Y and B_WORLD_Y
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + B_SPAWN_Y), de
    ld   (ix + B_WORLD_Y), de

    ; Read 24-bit Path Pointer
    ld   de, (hl)
    inc  hl
    inc  hl
    inc  hl
    ld   (ix + B_PATH_PTR), de

    ld   (ix + B_WP_IDX), 0

    push hl
    push bc
    call Load_Blob_Waypoint_IX
    pop  bc
    pop  hl

    ld   de, BLOB_STRUCT_SIZE
    add  ix, de
    djnz .spawn_blob_loop
  
.done_init_blobs:
    pop  ix
    ret

; ===================================================================
; Update_All_Blobs
; Called every frame in MainGameLoop.
; ===================================================================
Update_All_Blobs:
    ; Tick shared 8-step animation counter (0..7)
    ld   hl, blob_global_delay
    inc  (hl)
    ld   a, (hl)
    cp   6
    jr   c, .start_blob_pool
    ld   (hl), 0

    ld   a, (blob_global_frame)
    inc  a
    and  7
    ld   (blob_global_frame), a

.start_blob_pool:
    ld   ix, Blob_Pool
    ld   c, MAX_BLOBS

.pool_blob_loop:
    push bc

    ld   a, (ix + B_ACTIVE)
    or   a
    jr   z, .next_blob

    call Update_Single_Blob_AI

.next_blob:
    ld   de, BLOB_STRUCT_SIZE
    add  ix, de
    pop  bc
    dec  c
    jr   nz, .pool_blob_loop
    ret

; ===================================================================
; Update_Single_Blob_AI
; Checks proximity to player, switches Idle/Active, and steers path.
; ===================================================================
Update_Single_Blob_AI:
    ; If locked in Angry/Hit state (frame 61), hold position
    ld   a, (ix + B_STATE)
    cp   BLOB_STATE_ANGRY
    ret  z

    ; Check horizontal distance |player_x - B_WORLD_X| < BLOB_WAKE_DIST
    ld   hl, (player_x)
    ld   de, (ix + B_WORLD_X)
    or   a
    sbc  hl, de
    bit  7, h
    jr   z, .pos_dist
    ; Negate 24-bit HL
    ld   a, l
    cpl
    ld   l, a
    ld   a, h
    cpl
    ld   h, a
    inc  hl

.pos_dist:
    ld   a, h
    or   a
    jr   nz, .out_of_range      ; Distance >= 256px -> Sleep
    ld   a, l
    cp   BLOB_WAKE_DIST
    jr   nc, .out_of_range      ; Distance >= BLOB_WAKE_DIST -> Sleep

    ; --- Player Within Range: Wake Up & Patrol ---
    ld   (ix + B_STATE), BLOB_STATE_ACTIVE
    jr   .patrol_blob_path

.out_of_range:
    ; --- Player Moved Away: Stay at current position & switch to Idle ---
    ld   (ix + B_STATE), BLOB_STATE_IDLE
    ret

.patrol_blob_path:
    ; 1. Check Target X
    ld   hl, (ix + B_WORLD_X)
    ld   de, (ix + B_TARGET_X)
    or   a
    sbc  hl, de
    jr   nz, .steer_blob_x

    ; 2. Check Target Y
    ld   hl, (ix + B_WORLD_Y)
    ld   de, 0
    ld   e, (ix + B_TARGET_Y)
    ld   d, (ix + B_TARGET_Y + 1)
    or   a
    sbc  hl, de
    jr   nz, .steer_blob_y

    ; Waypoint reached -> Advance
    ld   a, (ix + B_WP_IDX)
    inc  a
    ld   (ix + B_WP_IDX), a
    call Load_Blob_Waypoint_IX
    ret

.steer_blob_x:
    ld   hl, (ix + B_WORLD_X)
    ld   de, (ix + B_TARGET_X)
    or   a
    sbc  hl, de
    jr   c, .move_blob_right

.move_blob_left:
    ld   hl, (ix + B_WORLD_X)
    dec  hl
    ld   (ix + B_WORLD_X), hl
    ret

.move_blob_right:
    ld   hl, (ix + B_WORLD_X)
    inc  hl
    ld   (ix + B_WORLD_X), hl
    ret

.steer_blob_y:
    ld   hl, (ix + B_WORLD_Y)
    ld   de, 0
    ld   e, (ix + B_TARGET_Y)
    ld   d, (ix + B_TARGET_Y + 1)
    or   a
    sbc  hl, de
    jr   c, .move_blob_down

.move_blob_up:
    ld   hl, (ix + B_WORLD_Y)
    dec  hl
    ld   (ix + B_WORLD_Y), hl
    ret

.move_blob_down:
    ld   hl, (ix + B_WORLD_Y)
    inc  hl
    ld   (ix + B_WORLD_Y), hl
    ret

; ===================================================================
; Load_Blob_Waypoint_IX
; ===================================================================
Load_Blob_Waypoint_IX:
    ld   hl, (ix + B_PATH_PTR)
    ld   a, (ix + B_WP_IDX)
    add  a, a
    add  a, a
    ld   de, 0
    ld   e, a
    add  hl, de

    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl

    ld   a, e
    and  d
    cp   $FF
    jr   z, .loop_blob_path

    ld   (ix + B_TARGET_X), de

    ld   a, (hl)
    ld   (ix + B_TARGET_Y), a
    inc  hl
    ld   a, (hl)
    ld   (ix + B_TARGET_Y + 1), a
    ret

.loop_blob_path:
    ld   (ix + B_WP_IDX), 0
    jr   Load_Blob_Waypoint_IX

; ===================================================================
; Render_Single_Blob
; Projects B_WORLD_X to ScreenX, culls off-screen, selects frame 50..61
; ===================================================================
Render_Single_Blob:
    ld   c, (ix + B_SPRITE_ID)
    Select_Sprite_8bit c
    Set_Sprite_Frame 11         ; Buffer 61 (red hit frame) = index 11
    ret

; ===================================================================
; Resolve_Blob_Bitmap
; Maps B_STATE to VDP Buffer IDs:
;   Idle   -> 50, 51, 52 (ping-pong)
;   Active -> 53, 54, 55, 56, 57, 58, 59, 60 (anim 1 -> anim 2)
;   Angry  -> 61 (hit/red)
; ===================================================================
Resolve_Blob_Bitmap:
    ld   a, (ix + B_STATE)
    cp   BLOB_STATE_ANGRY
    jr   z, .angry_frame
    cp   BLOB_STATE_ACTIVE
    jr   z, .active_frame

.idle_frame:
    ; Map 0..7 -> 0, 1, 2, 1, 0, 1, 2, 1 + 50
    ld   a, (blob_global_frame)
    and  3
    cp   3
    jr   nz, .add_idle_base
    ld   a, 1
.add_idle_base:
    add  a, 50
    ret

.active_frame:
    ; Map 0..7 -> 53..60 (plays Active Anim 1 [53..56] then Anim 2 [57..60])
    ld   a, (blob_global_frame)
    add  a, 53
    ret

.angry_frame:
    ld   a, 61
    ret