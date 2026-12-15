;----------------------------------------------------
; File: movePlatforms.inc
; Multi-Instance Dynamic Moving Platform Logic (ADL)
;----------------------------------------------------

; ===================================================================
; Init_World_Platforms
; Call inside load_world_data alongside Init_World_Gimps & Blobs.
; ===================================================================
Init_World_Platforms:
    push ix
    push hl
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS
    ld   c, PLAT_BASE_SPRITE

.clear_plat_loop:
    ld   (ix + P_ACTIVE), 0
    ld   (ix + P_SPRITE_ID), c
    ld   (ix + P_CARRYING), 0

    ; Attach current world's platform bitmap to hardware sprite C
    push bc
    Select_Sprite_8bit c
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 5                   ; Command 5: Clear frames for sprite C
    rst.lil $10

    ld   a, (current_platform_tile)
    ld   d, a
    Add_Frame_To_Sprite d
    Set_Sprite_Frame 0
    pop  bc

    ld   de, PLAT_STRUCT_SIZE
    add  ix, de
    inc  c
    djnz .clear_plat_loop

    pop hl
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS

.spawn_plat_loop:
    ld   a, (hl)
    cp   $FF
    jr   z, .done_init_plats

    ld   (ix + P_ACTIVE), a
    inc  hl

    ld   a, (hl)
    ld   (ix + P_AXIS), a
    inc  hl

    ld   a, (hl)
    ld   (ix + P_DIR), a
    inc  hl

    ld   a, (hl)
    ld   (ix + P_SPEED), a
    inc  hl

    ; Read 16-bit Min Bound -> 24-bit P_MIN_BOUND
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + P_MIN_BOUND), de

    ; Read 16-bit Max Bound -> 24-bit P_MAX_BOUND
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + P_MAX_BOUND), de

    ; Read 16-bit Start World X -> 24-bit P_WORLD_X
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + P_WORLD_X), de

    ; Read 16-bit Start World Y -> 24-bit P_WORLD_Y
    ld   de, 0
    ld   e, (hl)
    inc  hl
    ld   d, (hl)
    inc  hl
    ld   (ix + P_WORLD_Y), de

    ld   (ix + P_CARRYING), 0

    ld   de, PLAT_STRUCT_SIZE
    add  ix, de
    djnz .spawn_plat_loop
.done_init_plats:
    pop  ix
    ret

; ===================================================================
; Update_All_Platforms
; Called every frame in MainGameLoop (after Update_Camera!).
; ===================================================================
Update_All_Platforms:
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS

.plat_loop:
    push bc

    ld   a, (ix + P_ACTIVE)
    or   a
    jr   z, .next_plat

    call Update_Single_Platform

.next_plat:
    ld   de, PLAT_STRUCT_SIZE
    add  ix, de
    pop  bc
    djnz .plat_loop
    ret

; ===================================================================
; Update_Single_Platform
; Moves platform IX along X or Y axis and carries Eddy if riding.
; ===================================================================
Update_Single_Platform:
    ld   a, (ix + P_AXIS)
    or   a
    jr   z, .update_horizontal

; -------------------------------------------------------------------
; Vertical Platform Movement (Y-Axis)
; -------------------------------------------------------------------
.update_vertical:
    ld   a, (ix + P_DIR)
    or   a                        ; 0 = Moving Up
    jr   z, .move_plat_up

.move_plat_down:
    ld   hl, (ix + P_WORLD_Y)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    add  hl, de
    ld   (ix + P_WORLD_Y), hl

    ld   de, (ix + P_MAX_BOUND)
    or   a
    sbc  hl, de
    jr   c, .done_v_move

    ; Clamp to Max Bound & reverse Up (0)
    ld   hl, (ix + P_MAX_BOUND)
    ld   (ix + P_WORLD_Y), hl
    ld   (ix + P_DIR), 0
    jr   .done_v_move

.move_plat_up:
    ld   hl, (ix + P_WORLD_Y)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    or   a
    sbc  hl, de
    ld   (ix + P_WORLD_Y), hl

    ld   de, (ix + P_MIN_BOUND)
    or   a
    sbc  hl, de
    jr   nc, .done_v_move

    ; Clamp to Min Bound & reverse Down (1)
    ld   hl, (ix + P_MIN_BOUND)
    ld   (ix + P_WORLD_Y), hl
    ld   (ix + P_DIR), 1

.done_v_move:
    ; Carry player UP/DOWN if standing on THIS platform
    ld   a, (ix + P_CARRYING)
    or   a
    ret  z

    ; Release carry immediately if player jumped off
    ld   a, (IsOnPlatform)
    or   a
    jr   nz, .carry_player_v
    ld   (ix + P_CARRYING), 0
    ret

.carry_player_v:
    ld   hl, (ix + P_WORLD_Y)
    ld   de, -16
    add  hl, de
    ld   (player_y), hl

    ; Keep player grounded with zero vertical velocity while riding
    xor  a
    ld   (PlayerYVel), a
    ld   a, 1
    ld   (IsGrounded), a
    ret

; -------------------------------------------------------------------
; Horizontal Platform Movement (X-Axis)
; -------------------------------------------------------------------
.update_horizontal:
    ld   a, (ix + P_DIR)
    cp   2
    jr   z, .move_plat_right

.move_plat_left:
    ld   hl, (ix + P_WORLD_X)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    or   a
    sbc  hl, de
    ld   (ix + P_WORLD_X), hl

    ld   de, (ix + P_MIN_BOUND)
    or   a
    sbc  hl, de
    jr   nc, .done_h_move

    ; Clamp to Min Bound & reverse Right (2)
    ld   hl, (ix + P_MIN_BOUND)
    ld   (ix + P_WORLD_X), hl
    ld   (ix + P_DIR), 2
    jr   .done_h_move

.move_plat_right:
    ld   hl, (ix + P_WORLD_X)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    add  hl, de
    ld   (ix + P_WORLD_X), hl

    ld   de, (ix + P_MAX_BOUND)
    or   a
    sbc  hl, de
    jr   c, .done_h_move

    ; Clamp to Max Bound & reverse Left (3)
    ld   hl, (ix + P_MAX_BOUND)
    ld   (ix + P_WORLD_X), hl
    ld   (ix + P_DIR), 3

.done_h_move:
    ; Carry player LEFT/RIGHT if standing on THIS platform
    ld   a, (ix + P_CARRYING)
    or   a
    ret  z

    ld   a, (ix + P_DIR)
    cp   2
    jr   z, .carry_player_right

.carry_player_left:
    ld   hl, (player_x)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    or   a
    sbc  hl, de
    ld   (player_x), hl
    ret

.carry_player_right:
    ld   hl, (player_x)
    ld   de, 0
    ld   e, (ix + P_SPEED)
    add  hl, de
    ld   (player_x), hl
    ret

