;====================================================================
; File: gimpMovement.inc
; Description: Multi-Instance Direct Path Follower for Agon Light (ADL)
;====================================================================

; ===================================================================
; Init_World_Gimps
; Call once when starting/reloading a world (e.g., in load_world).
; Populates Gimp_Pool from World_Gimp_Table[current_world_id].
; ===================================================================
Init_World_Gimps:
    push ix
    push hl
    ; 1. Clear all slots in Gimp_Pool & hide their hardware sprites
    ld   ix, Gimp_Pool
    ld   b, MAX_GIMPS
    ld   c, GIMP_BASE_SPRITE

.clear_gimp_loop:
    ld   (ix + G_ACTIVE), 0
    ld   (ix + G_SPRITE_ID), c

    ld   de, GIMP_STRUCT_SIZE
    add  ix, de
    inc  c
    djnz .clear_gimp_loop

    pop  hl
    ld   ix, Gimp_Pool
    ld   b, MAX_GIMPS

.spawn_loop:
    ld   a, (hl)                ; Read active flag or $FF terminator
    cp   $FF
    jr   z, .done_init_gimps                      ; Reached end of spawn list

    ld   (ix + G_ACTIVE), a
    inc  hl

    ; Read Start World X (16-bit in table -> 24-bit in struct)
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + G_WORLD_X), de

    ; Read Start World Y (16-bit in table -> 24-bit in struct)
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + G_WORLD_Y), de

    ; Read 24-bit Path Pointer
    ld   de, (hl)
    inc  hl
    inc  hl
    inc  hl
    ld   (ix + G_PATH_PTR), de

    ; Reset waypoint index & animation defaults
    ld   (ix + G_WP_IDX), 0
    ld   (ix + G_SAVED_DIR), 2
    ld   (ix + G_ANIM_FRAME), 0

    ; Load first waypoint target into G_TARGET_X / G_TARGET_Y
    push hl
    push bc
    call Load_Gimp_Waypoint_IX
    pop  bc
    pop  hl

    ld   de, GIMP_STRUCT_SIZE
    add  ix, de
    djnz .spawn_loop
    
.done_init_gimps:
    pop  ix
    ret

; ===================================================================
; Update_All_Gimps
; Called every frame in MainGameLoop.
; ===================================================================
Update_All_Gimps:
    ; Tick shared animation timer once per frame
    ld   hl, gimp_global_delay
    inc  (hl)
    ld   a, (hl)
    cp   6
    jr   c, .no_anim_tick
    ld   (hl), 0
    ld   b, 1                   ; B = 1: Advance animation frame this tick
    jr   .start_pool_loop

.no_anim_tick:
    ld   b, 0                   ; B = 0: Hold current animation frame

.start_pool_loop:
    ld   ix, Gimp_Pool
    ld   c, MAX_GIMPS

.pool_loop:
    push bc                     ; Save C (loop counter) and B (anim tick flag)

    ld   a, (ix + G_ACTIVE)
    or   a
    jr   z, .next_slot          ; Skip inactive Gimp

    ; 1. Update AI & World Coordinates
    call Update_Single_Gimp_AI

    ; 2. Advance Animation Frame if B == 1
    pop  bc
    push bc
    ld   a, b
    or   a
    jr   z, .next_slot

    ld   a, (ix + G_ANIM_FRAME)
    inc  a
    and  3                      ; Cycle 0..3
    ld   (ix + G_ANIM_FRAME), a

.next_slot:
    ld   de, GIMP_STRUCT_SIZE
    add  ix, de
    pop  bc
    dec  c
    jr   nz, .pool_loop
    ret

; ===================================================================
; Update_Single_Gimp_AI
; Steers Gimp (IX) 1 pixel per frame toward (ix + G_TARGET_X/Y).
; ===================================================================
Update_Single_Gimp_AI:
    ; 1. Check Target X
    ld   hl, (ix + G_WORLD_X)
    ld   de, (ix + G_TARGET_X)
    or   a
    sbc  hl, de
    jr   nz, .steer_x

    ; 2. Check Target Y
    ld   hl, (ix + G_WORLD_Y)
    ld   de, (ix + G_TARGET_Y)
    or   a
    sbc  hl, de
    jr   nz, .steer_y

    ; Target reached -> Advance waypoint index
    ld   a, (ix + G_WP_IDX)
    inc  a
    ld   (ix + G_WP_IDX), a
    call Load_Gimp_Waypoint_IX
    ret

.steer_x:
    ld   hl, (ix + G_WORLD_X)
    ld   de, (ix + G_TARGET_X)
    or   a
    sbc  hl, de
    jr   c, .move_gimp_right

.move_gimp_left:
    ld   hl, (ix + G_WORLD_X)
    dec  hl
    ld   (ix + G_WORLD_X), hl
    ld   (ix + G_SAVED_DIR), 3
    ret

.move_gimp_right:
    ld   hl, (ix + G_WORLD_X)
    inc  hl
    ld   (ix + G_WORLD_X), hl
    ld   (ix + G_SAVED_DIR), 2
    ret

.steer_y:
    ld   hl, (ix + G_WORLD_Y)
    ld   de, (ix + G_TARGET_Y)
    or   a
    sbc  hl, de
    jr   c, .move_gimp_down

.move_gimp_up:
    ld   hl, (ix + G_WORLD_Y)
    dec  hl
    ld   (ix + G_WORLD_Y), hl
    ld   (ix + G_SAVED_DIR), 0
    ret

.move_gimp_down:
    ld   hl, (ix + G_WORLD_Y)
    inc  hl
    ld   (ix + G_WORLD_Y), hl
    ld   (ix + G_SAVED_DIR), 1
    ret

; ===================================================================
; Load_Gimp_Waypoint_IX
; Reads next (X, Y) pair from (ix + G_PATH_PTR) at (ix + G_WP_IDX).
; ===================================================================
Load_Gimp_Waypoint_IX:
    ld   hl, (ix + G_PATH_PTR)

    ; Offset = G_WP_IDX * 4
    ld   a, (ix + G_WP_IDX)
    add  a, a
    add  a, a
    ld   de, 0
    ld   e, a
    add  hl, de

    ; Read Target X
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl

    ; Check $FFFF terminator
    ld   a, e
    and  d
    cp   $FF
    jr   z, .loop_path

    ld   (ix + G_TARGET_X), de

    ; Read Target Y
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    ld   (ix + G_TARGET_Y), de
    ret

.loop_path:
    ld   (ix + G_WP_IDX), 0
    jr   Load_Gimp_Waypoint_IX



; ===================================================================
; Resolve_Gimp_Bitmap
; Returns Bitmap ID in A based on (ix + G_SAVED_DIR) & (ix + G_ANIM_FRAME)
; ===================================================================
Resolve_Gimp_Bitmap:
    ld   b, (ix + G_ANIM_FRAME)
    ld   a, (ix + G_SAVED_DIR)
    cp   3
    jr   z, .dir_left
    cp   2
    jr   z, .dir_right

    ; Up / Down (Frames: 40, 39, 41, 39)
    ld   a, b
    or   a
    ld   a, 40
    ret  z
    ld   a, b
    cp   2
    ld   a, 41
    ret  z
    ld   a, 39
    ret

.dir_right:
    ; Right (Frames: 37, 36, 38, 36)
    ld   a, b
    or   a
    ld   a, 37
    ret  z
    ld   a, b
    cp   2
    ld   a, 38
    ret  z
    ld   a, 36
    ret

.dir_left:
    ; Left (Frames: 34, 33, 35, 33)
    ld   a, b
    or   a
    ld   a, 34
    ret  z
    ld   a, b
    cp   2
    ld   a, 35
    ret  z
    ld   a, 33
    ret