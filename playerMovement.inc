; =========================================================================
; File: playerMovement.inc
; Description: Player input handling, horizontal collision probes, ladder
;              climbing/snapping, jump validation, and animation frame
;              selection for Eddy.
; =========================================================================

; =========================================================================
; Movement_anim
; Master per-frame player input and movement controller.
; =========================================================================
Movement_anim:
    xor  a
    ld   (is_moving), a

    ; 1. Check Jump (Keyboard Space or Joystick Button 1)
    call Check_Jump_Input
    jr   z, .check_grounded_priority
    call TryJump

.check_grounded_priority:
    ; Prioritize Left/Right when grounded so diagonal joystick tilt
    ; never snags Eddy onto a ladder while walking across one.
    ld   a, (IsGrounded)
    or   a
    jp   nz, .check_left_first

.check_up:
    ; 2. Check Up (Ladder Climbing)
    call Check_Up_Input
    jr   z, .check_down

    ld   a, (IsGrounded)
    or   a
    jr   z, .check_up_ladder
    call Check_Sign_Interaction
    jp   c, update_animation

.check_up_ladder:

    ; Block ladder mounting while ascending in a jump
    ld   a, (PlayerYVel)
    bit  7, a
    jr   nz, .check_down

    call Check_Ladder_Alignment
    jr   z, .on_ladder_top_end

    call ClimbUp
    jp   update_animation

.on_ladder_top_end:
    ld   a, (IsOnLadder)
    or   a
    jr   z, .check_down
    xor  a
    ld   (is_moving), a
    ld   a, 1
    ld   (player_saved_dir), a
    jp   update_animation

.check_down:
    ; 3. Check Down (Ladder Descending)
    call Check_Down_Input
    jr   z, .check_air_horiz

    call Check_Ladder_Alignment
    jr   z, .on_ladder_bottom_end

    call ClimbDown
    jp   update_animation

.on_ladder_bottom_end:
    ld   a, (IsOnLadder)
    or   a
    jr   z, .check_air_horiz
    xor  a
    ld   (is_moving), a
    ld   a, 0
    ld   (player_saved_dir), a
    jp   update_animation

.check_air_horiz:
    ; 4. Mid-air Left
    call Check_Left_Input
    jr   z, .check_air_right

    ld   a, 3
    ld   (player_saved_dir), a
    ld   a, 1
    ld   (is_moving), a
    call check_left
    jp   update_animation

.check_air_right:
    ; 5. Mid-air Right
    call Check_Right_Input
    jp   z, update_animation

    ld   a, 2
    ld   (player_saved_dir), a
    ld   a, 1
    ld   (is_moving), a
    call check_right
    jp   update_animation

.check_left_first:
    ; Grounded Left (takes priority over Up/Down)
    call Check_Left_Input
    jr   z, .check_right_first

    xor  a
    ld   (IsOnLadder), a
    ld   a, 3
    ld   (player_saved_dir), a
    ld   a, 1
    ld   (is_moving), a
    call check_left
    jp   update_animation

.check_right_first:
    ; Grounded Right (takes priority over Up/Down)
    call Check_Right_Input
    jp   z, .check_up

    xor  a
    ld   (IsOnLadder), a
    ld   a, 2
    ld   (player_saved_dir), a
    ld   a, 1
    ld   (is_moving), a
    call check_right
    jp   update_animation

set_moving:
    ld   a, 1
    ld   (is_moving), a
    ld   a, 6
    ld   (move_timeout), a
    ret

; =========================================================================
; TryJump
; Applies JUMP_IMPULSE if Eddy is grounded (or on a moving platform) and
; not overlapping a ladder.
; =========================================================================
TryJump:
    ld   a, (IsOnLadder)
    or   a
    ret  nz

    ; Probe torso center to prevent jumping while overlapping a ladder
    push hl
    push de
    push bc

    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords

    pop  bc
    pop  de
    pop  hl

    cp   ladder1Tile
    ret  z
    cp   ladder2Tile
    ret  z
    cp   ladder3Tile
    ret  z

    ld   a, (IsGrounded)
    ld   b, a
    ld   a, (IsOnPlatform)
    or   b
    ret  z

    xor  a
    ld   (IsGrounded), a
    ld   (IsOnPlatform), a
    call Clear_All_Platform_Carrying
    ld   a, JUMP_IMPULSE
    ld   (PlayerYVel), a

    ; Easy mode: grant 1 extra hang-time frame mid-arc (+3px height)
    ld   a, (easy_mode_active)
    or   a
    jr   z, .no_easy_float
    ld   a, 1
.no_easy_float:
    ld   (jump_float_timer), a

    call playJump
    ret

Clear_All_Platform_Carrying:
    push ix
    push bc
    push de
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS
    ld   de, PLAT_STRUCT_SIZE
.clear_carry_loop:
    ld   (ix + P_CARRYING), 0
    add  ix, de
    djnz .clear_carry_loop
    pop  de
    pop  bc
    pop  ix
    ret

; =========================================================================
; Check_Ladder_Overlap & Check_Ladder_Alignment
; =========================================================================
Check_Ladder_Overlap:
    ld   hl, (player_y)
    ld   bc, 16
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    cp   ladder1Tile
    jr   z, .is_ladder
    cp   ladder2Tile
    jr   z, .is_ladder

    ld   hl, (player_y)
    ld   bc, 4
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    cp   ladder1Tile
    jr   z, .is_ladder
    cp   ladder2Tile
    jr   z, .is_ladder

    xor  a
    ret

.is_ladder:
    or   a
    ld   a, 1
    ret

Check_Ladder_Alignment:
    ; Probe 1: Feet (Y + 15)
    ld   hl, (player_y)
    ld   bc, 15
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    cp   ladder1Tile
    jr   z, .aligned_check
    cp   ladder2Tile
    jr   z, .aligned_check
    cp   ladder3Tile
    jr   z, .aligned_check

    ; Probe 2: Torso (Y + 8)
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    cp   ladder1Tile
    jr   z, .aligned_check
    cp   ladder2Tile
    jr   z, .aligned_check
    cp   ladder3Tile
    jr   z, .aligned_check

    xor  a
    ret

.aligned_check:
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    and  $F0
    add  a, 8

    sub  l
    jp   p, .abs_ok
    neg
.abs_ok:
    cp   6
    jr   nc, .not_aligned

    ; Snap player X flush to the ladder column
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    and  $F0
    ld   l, a
    ld   (player_x), hl

    or   a
    ld   a, 1
    ret

.not_aligned:
    xor  a
    ret

; =========================================================================
; ClimbUp & ClimbDown
; Vertical ladder movement and top/bottom dismount snapping.
; =========================================================================
ClimbUp:
    ld   hl, (player_y)
    ld   a, h
    or   l
    ret  z
    dec  hl
    ld   (player_y), hl

    ; Probe head/chest (Y + 2)
    push hl
    ld   de, 2
    add  hl, de
    ex   de, hl
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    call get_tile_at_coords
    pop  hl

    cp   ladder3Tile
    jr   z, .check_ladder3_top

    ld   b, a
    ld   a, (current_sky_tile)
    cp   b
    jp   z, .snap_feet_to_top
    ld   a, b

    call Is_Solid_Wall
    jp   z, .snap_feet_to_floor

    ; Probe feet (Y + 16)
    push hl
    ld   de, 16
    add  hl, de
    ex   de, hl
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    call get_tile_at_coords
    pop  hl

    call Is_Solid_Wall
    jp   z, .snap_feet_to_floor

.continue_climb_up:
    ld   a, 1
    ld   (IsOnLadder), a
    call set_moving
    ret

.check_ladder3_top:
    ld   a, e
    and  $F0
    cp   l
    jr   c, .continue_climb_up

    ld   hl, 0
    ld   l, a
    ld   (player_y), hl

    xor  a
    ld   (IsOnLadder), a
    ld   (is_moving), a
    ld   a, 1
    ld   (IsGrounded), a
    ret

ClimbDown:
    ld   hl, (player_y)
    inc  hl
    ld   (player_y), hl

    push hl
    ld   de, 17
    add  hl, de
    ex   de, hl
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    call get_tile_at_coords
    pop  hl

    call Is_Solid_Wall
    jp   z, .snap_feet_to_floor

    ld   a, 1
    ld   (IsOnLadder), a
    call set_moving
    ret

.snap_feet_to_top:
    ld   a, e
    and  $F0
    add  a, 16
    ld   hl, 0
    ld   l, a
    ld   (player_y), hl

    xor  a
    ld   (IsOnLadder), a
    ld   (is_moving), a
    ld   a, 1
    ld   (IsGrounded), a
    ret

.snap_feet_to_floor:
    ld   a, e
    and  $F0
    sub  16
    ld   hl, 0
    ld   l, a
    ld   (player_y), hl

    xor  a
    ld   (IsOnLadder), a
    ld   (is_moving), a
    ld   a, 1
    ld   (IsGrounded), a
    ret

; =========================================================================
; Horizontal Movement & Wall Collision Probes
; =========================================================================
check_right:
    ld   hl, (player_x)
    ld   de, MAX_WORLD_X
    or   a
    sbc  hl, de
    jr   c, .within_world_bounds

    ld   hl, MAX_WORLD_X
    ld   (player_x), hl
    jp   update_animation

.within_world_bounds:
    ; Chest probe (X + 16, Y + 4)
    ld   hl, (player_y)
    ld   bc, 4
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 16
    add  hl, bc

    call get_tile_at_coords
    call Is_Solid_Wall
    jp   z, update_animation

    ; Feet probe (X + 16, Y + 14)
    ld   hl, (player_y)
    ld   bc, 14
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 16
    add  hl, bc

    call get_tile_at_coords
    call Is_Solid_Wall
    jp   z, update_animation

    ld   hl, (player_x)
    inc  hl
    ld   (player_x), hl
    jp   update_animation

check_left:
    ld   hl, (player_x)
    ld   a, h
    or   l
    jp   z, update_animation

    ; Chest probe (X, Y + 4)
    ld   hl, (player_y)
    ld   bc, 4
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)

    call get_tile_at_coords
    call Is_Solid_Wall
    jp   z, update_animation

    ; Feet probe (X, Y + 14)
    ld   hl, (player_y)
    ld   bc, 14
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)

    call get_tile_at_coords
    call Is_Solid_Wall
    jp   z, update_animation

    ld   hl, (player_x)
    dec  hl
    ld   (player_x), hl
    jp   update_animation

; =========================================================================
; Animation Frame Resolution
; Selects VDP bitmap ID (4..16) for Eddy based on movement, ladder, and jump.
; =========================================================================
update_animation:
    ld   a, (is_moving)
    or   a
    jp   z, force_idle
    ld   hl, anim_delay
    inc  (hl)
    ld   a, (hl)
    cp   6
    jp   c, resolve_frame
    ld   (hl), 0
    ld   hl, anim_frame
    inc  (hl)
    ld   a, (hl)
    cp   4
    jp   c, resolve_frame
    ld   (hl), 0
    jp   resolve_frame

force_idle:
    xor  a
    ld   (anim_delay), a
    ld   a, 3
    ld   (anim_frame), a

resolve_frame:
    ld   a, (IsOnLadder)
    or   a
    jr   z, .check_jump_state
    jp   map_up

.check_jump_state:
    ld   a, (IsGrounded)
    or   a
    jr   z, .show_jump_frame

    ld   a, (player_saved_dir)
    cp   3
    jp   z, map_left
    cp   2
    jp   z, map_right

    ld   a, 2
    ld   (player_saved_dir), a
    jp   map_right

.show_jump_frame:
    ld   a, (player_saved_dir)
    cp   3
    jp   z, map_jump_left
    jp   map_jump_right

map_up:
    ld   a, (anim_frame)
    or   a
    jp   z, use_bm_11
    cp   1
    jp   z, use_bm_12
    cp   2
    jp   z, use_bm_11
    jp   use_bm_12

map_right:
    ld   a, (anim_frame)
    or   a
    jp   z, use_bm_5
    cp   1
    jp   z, use_bm_4
    cp   2
    jp   z, use_bm_6
    jp   use_bm_4

map_left:
    ld   a, (anim_frame)
    or   a
    jp   z, use_bm_8
    cp   1
    jp   z, use_bm_7
    cp   2
    jp   z, use_bm_9
    jp   use_bm_7

map_jump_right:
    ld   a, (anim_frame)
    or   a
    jp   z, use_bm_13
    cp   1
    jp   z, use_bm_14
    cp   2
    jp   z, use_bm_13
    jp   use_bm_14

map_jump_left:
    ld   a, (anim_frame)
    or   a
    jp   z, use_bm_15
    cp   1
    jp   z, use_bm_16
    cp   2
    jp   z, use_bm_15
    jp   use_bm_16

use_bm_4:
    ld   a, 4
    jp   send_vdu
use_bm_5:
    ld   a, 5
    jp   send_vdu
use_bm_6:
    ld   a, 6
    jp   send_vdu
use_bm_7:
    ld   a, 7
    jp   send_vdu
use_bm_8:
    ld   a, 8
    jp   send_vdu
use_bm_9:
    ld   a, 9
    jp   send_vdu
use_bm_11:
    ld   a, 11
    jp   send_vdu
use_bm_12:
    ld   a, 12
    jp   send_vdu
use_bm_13:
    ld   a, 13
    jp   send_vdu
use_bm_14:
    ld   a, 14
    jp   send_vdu
use_bm_15:
    ld   a, 15
    jp   send_vdu
use_bm_16:
    ld   a, 16
    jp   send_vdu

send_vdu:
    ld   (Player_Bitmap_ID), a
    ret