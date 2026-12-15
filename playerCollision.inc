; =========================================================================
; File: playerCollision.inc
; Description: Gravity physics, floor/ceiling/platform collision, fall
;              damage, hazard and enemy AABB death checks, exit shroom
;              spawning, and map tile removal helpers.
; =========================================================================

; =========================================================================
; UpdatePhysics
; Core per-frame physics and world interaction routine.
; =========================================================================
UpdatePhysics:
    ; 1. Check pickups, portals, exit shroom, hazards, and enemies
    call Check_Coin_Collection
    call Check_Bottle_Collection
    call Check_Portal_Collision
    call Check_xlife_Collection
    call Check_Shroom_Collision
    call Check_Death_Collision

    ; 2. Ladder climbing state overrides gravity
    ld   a, (IsOnLadder)
    or   a
    jr   z, .apply_gravity

    xor  a
    ld   (PlayerYVel), a
    ld   hl, 0
    ld   (fall_start_y), hl

    call Check_Ladder_Overlap
    jr   nz, .still_climbing

    xor  a
    ld   (IsOnLadder), a
    jr   .apply_gravity

.still_climbing:
    xor  a
    ld   (PlayerYVel), a
    ld   (IsGrounded), a
    ret

.apply_gravity:
    ; 3. Track jump apex / fall start Y for fall-damage evaluation
    ld   a, (PlayerYVel)
    bit  7, a
    jr   z, .check_descending

    ld   hl, (player_y)
    ld   (fall_start_y), hl
    jr   .calc_candidate_y

.check_descending:
    ld   hl, (fall_start_y)
    ld   a, h
    or   l
    jr   nz, .calc_candidate_y

    ld   hl, (player_y)
    ld   (fall_start_y), hl

.calc_candidate_y:
    ; 4. Compute Candidate Y Position (24-bit signed velocity extension)
    ld   hl, (player_y)
    ld   a, (PlayerYVel)
    or   a
    jr   z, .do_gravity

    bit  7, a
    jr   z, .pos_vel
    ld   de, -256
    ld   e, a
    jr   .add_vel
.pos_vel:
    ld   de, 0
    ld   e, a
.add_vel:
    add  hl, de

.do_gravity:
; Easy-mode mid-arc hang-time: hold PlayerYVel at EASY_HOLD_VEL (-3) for 1 frame (+3px)
    ld   a, (jump_float_timer)
    or   a
    jr   z, .normal_gravity

    ld   a, (PlayerYVel)
    cp   EASY_HOLD_VEL
    jp   nz, .normal_gravity

    xor  a
    ld   (jump_float_timer), a
    jp   .check_collision

.normal_gravity:
    ; 5. Apply Gravity Acceleration up to MAX_FALL_SPEED
    ld   a, (PlayerYVel)
    bit  7, a
    jr   nz, .add_gravity
    cp   MAX_FALL_SPEED
    jr   nc, .check_collision

.add_gravity:
    add  a, GRAVITY
    ld   (PlayerYVel), a

.check_collision:
    ; 6. Upward Ceiling Collision Check (PlayerYVel < 0)
    ld   a, (PlayerYVel)
    bit  7, a
    jr   z, .check_downward_collision

    push hl
    ex   de, hl
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    call Is_Solid_Tile
    pop  hl
    jr   nz, .in_air

    xor  a
    ld   (PlayerYVel), a
    jr   .in_air

.check_downward_collision:
    or   a
    jp   z, .in_air

    ; 7. Downward Moving Platform & Ground Collision Check
    push hl

    push hl
    pop  de
    ld   bc, 16
    ex   de, hl
    add  hl, bc
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call Check_Platform_Collision
    jp   c, .hit_platform

    ; Primary Foot Probe (Candidate Y + 16)
    pop  hl
    push hl

    ld   de, 16
    add  hl, de
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    call Is_Solid_Tile
    jr   z, .hit_ground

    ; Swept Mid-Foot Probe (Candidate Y + 8)
    pop  hl
    push hl

    ld   de, 8
    add  hl, de
    ex   de, hl

    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc

    call get_tile_at_coords
    call Is_Solid_Tile
    jr   z, .hit_ground

    pop  hl
.in_air:
    xor  a
    ld   (IsGrounded), a
    ld   (IsOnPlatform), a
    ld   (player_y), hl
    ret

.hit_ground:
    pop  hl
    ld   a, 1
    ld   (IsGrounded), a
    xor  a
    ld   (PlayerYVel), a
    ld   (IsOnPlatform), a

    ; Snap Player Y flush to top of landed tile
    ld   a, e
    and  $F0
    sub  16
    ld   hl, 0
    ld   l, a
    ld   (player_y), hl

    ; Fall damage check
    ld   de, (fall_start_y)
    ld   a, d
    or   e
    jr   z, .no_fall_damage

    or   a
    sbc  hl, de
    jr   c, .no_fall_damage
    jr   z, .no_fall_damage

    ld   de, max_fall_ht
    or   a
    sbc  hl, de
    jr   c, .no_fall_damage

    ld   hl, 0
    ld   (fall_start_y), hl
    call Lose_life
    ret

.no_fall_damage:
    ld   hl, 0
    ld   (fall_start_y), hl
    ret

.hit_platform:
    pop  hl
    ld   a, 1
    ld   (IsGrounded), a
    ld   (IsOnPlatform), a
    xor  a
    ld   (PlayerYVel), a

    ; Snap flush on top of the specific platform (IX) Eddy landed on
    ld   hl, (ix + P_WORLD_Y)
    ld   bc, -16
    add  hl, bc
    ld   (player_y), hl
    ret

; =========================================================================
; Solid Tile, Wall & Hazard Classification Helpers
; Output: Z flag set if tile ID in A matches category
; =========================================================================
Is_Solid_Tile:
    cp   ladder1Tile
    ret  z
    cp   ladder2Tile
    ret  z
    ; Fall through into Is_Solid_Wall

Is_Solid_Wall:
    cp   floorTile
    ret  z
    cp   wallTile
    ret  z
    cp   skyWallTile
    ret  z
    cp   wall1Tile
    ret  z
    cp   bedrock2Tile
    ret  z
    cp   bridge1Tile
    ret  z
    cp   bridge2Tile
    ret  z
    cp   bridge3Tile
    ret  z
    cp   box1Tile
    ret  z
    cp   box2Tile
    ret  z
    cp   crateTile
    ret  z
    cp   iceFloorTile
    ret  z
    cp   iceBlockTile
    ret  z
    cp   caveWall1Tile
    ret  z
    cp   caveBedrockTile
    ret  z
    cp   snowFloorTile
    ret  z
    cp   caveWall2Tile
    ret  z
    cp   caveBox1Tile
    ret  z
    cp   caveBox2Tile
    ret

Is_Hazard_Tile:
    cp   waterTile
    ret  z
    cp   orangeTile
    ret  z
    cp   lavaBigTile
    ret  z
    cp   lavaSmallTile
    ret

; =========================================================================
; Check_Death_Collision & Lose_life
; Tests tile hazards and Gimp/Blob AABB overlaps, then runs death sequence.
; =========================================================================
Check_Death_Collision:
    ; 1. Tile Hazard Check at Player Center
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
    call Is_Hazard_Tile
    jp   z, .trigger_death

    ; 2. Active Gimps AABB Overlap (|dx| < 12 && |dy| < 12)
    ld   ix, Gimp_Pool
    ld   b, MAX_GIMPS

.check_gimp_loop:
    ld   a, (ix + G_ACTIVE)
    or   a
    jr   z, .next_gimp_col

    ld   hl, (player_x)
    ld   de, (ix + G_WORLD_X)
    or   a
    sbc  hl, de
    call .get_abs_hl
    ld   a, h
    or   a
    jr   nz, .next_gimp_col
    ld   a, l
    cp   12
    jr   nc, .next_gimp_col

    ld   hl, (player_y)
    ld   de, (ix + G_WORLD_Y)
    or   a
    sbc  hl, de
    call .get_abs_hl
    ld   a, h
    or   a
    jr   nz, .next_gimp_col
    ld   a, l
    cp   12
    jr   c, .trigger_death

.next_gimp_col:
    ld   de, GIMP_STRUCT_SIZE
    add  ix, de
    djnz .check_gimp_loop

    ; 3. Active Blobs AABB Overlap (|dx| < 12 && |dy| < 12)
    ld   ix, Blob_Pool
    ld   b, MAX_BLOBS

.check_blob_loop:
    ld   a, (ix + B_ACTIVE)
    or   a
    jr   z, .next_blob_col

    ld   hl, (player_x)
    ld   de, (ix + B_WORLD_X)
    or   a
    sbc  hl, de
    call .get_abs_hl
    ld   a, h
    or   a
    jr   nz, .next_blob_col
    ld   a, l
    cp   12
    jr   nc, .next_blob_col

    ld   hl, (player_y)
    ld   de, (ix + B_WORLD_Y)
    or   a
    sbc  hl, de
    call .get_abs_hl
    ld   a, h
    or   a
    jr   nz, .next_blob_col
    ld   a, l
    cp   12
    jr   c, .blob_hit_player

.next_blob_col:
    ld   de, BLOB_STRUCT_SIZE
    add  ix, de
    djnz .check_blob_loop
    ret

.blob_hit_player:
    ; Flash the attacking Blob to Angry Red frame (61) before death freeze
    ld   (ix + B_STATE), BLOB_STATE_ANGRY
    push bc
    call Render_Single_Blob
    pop  bc

.trigger_death:
    call Lose_life
    ret

.get_abs_hl:
    bit  7, h
    ret  z
    ld   a, l
    cpl
    ld   l, a
    ld   a, h
    cpl
    ld   h, a
    inc  hl
    ret

; -------------------------------------------------------------------------
; Lose_life
; Decrements lives, plays death SFX/freeze, and either respawns Eddy or
; hides sprites for the Game Over transition.
; -------------------------------------------------------------------------
Lose_life:
    ld   a, (player_lives_rem)
    dec  a
    ld   (player_lives_rem), a
    call show_hud_lives

    call playDeath
    ld   b, 50
    call Delay_Frames_Timer

    ld   a, (player_lives_rem)
    or   a
    jr   nz, .respawn_player

    call Hide_All_Sprites
    ret

.respawn_player:
    ld   hl, Trans_Ready_String
    ld   c, 10
    ld   b, transition_duration
    call Screen_Transition

    call load_world_data

    push ix
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   (last_vblank_tick), a
    pop  ix
    ret

; =========================================================================
; Check_Platform_Collision
; Tests if player's feet (HL = Foot X, DE = Foot Y) touch any active
; moving platform in Platform_Pool.
; Output: Carry set (C) on hit, with IX pointing to hit platform.
; =========================================================================
Check_Platform_Collision:
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS

.check_plat_loop:
    ld   (ix + P_CARRYING), 0

    ld   a, (ix + P_ACTIVE)
    or   a
    jr   z, .next_plat_col

    push hl
    push de
    push bc

    ; Verify Y overlap: 0 <= (Foot Y - P_WORLD_Y) < 9
    ld   hl, (ix + P_WORLD_Y)
    ex   de, hl
    or   a
    sbc  hl, de

    ld   a, h
    or   a
    jr   nz, .no_plat_hit
    ld   a, l
    cp   9
    jr   nc, .no_plat_hit

    pop  bc
    pop  de
    pop  hl
    push hl
    push de
    push bc

    ; Verify X overlap: 0 <= (Foot X - P_WORLD_X) < 16
    ld   de, (ix + P_WORLD_X)
    or   a
    sbc  hl, de

    ld   a, h
    or   a
    jr   nz, .no_plat_hit
    ld   a, l
    cp   16
    jr   nc, .no_plat_hit

    pop  bc
    pop  de
    pop  hl
    ld   (ix + P_CARRYING), 1
    scf
    ret

.no_plat_hit:
    pop  bc
    pop  de
    pop  hl

.next_plat_col:
    push de
    ld   de, PLAT_STRUCT_SIZE
    add  ix, de
    pop  de
    djnz .check_plat_loop

    or   a
    ret

; =========================================================================
; THIS IS ALL FOR THE EXIT PORTAL (TILE 44) SPAWNED BY COLLECTING ALL COINS IN A WORLD
; Check_Shroom_Collision & Draw_Shroom
; Spawns exit shroom (tile 44) once shroom_coin_count coins are collected,
; and advances to the next world when touched.
; =========================================================================
Check_Shroom_Collision:
    ld   a, (shroom_is_active)
    or   a
    jr   nz, .check_shroom_touch

    ld   a, (shroom_coin_count)
    ld   b, a
    ld   a, (world_coins_collected)
    cp   b
    jr   c, .exit_shroom

    call Draw_Shroom

.check_shroom_touch:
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
    cp   shroomTile
    ret  nz

    call Load_Next_World

.exit_shroom:
    ret

Draw_Shroom:
    push af
    push bc
    push de
    push hl

    ld   a, 1
    ld   (shroom_is_active), a

    ld   hl, (shroom_spawn_x)
    ld   c, 0
    call Retained_Column_Index
    ld   c, a

    ld   a, (shroom_spawn_y)
    rrca
    rrca
    rrca
    rrca
    and  15
    ld   e, a

    ld   a, shroomTile
    call Set_Map_Tile_At_Col_Row
    call Queue_Tile_Redraw

    pop  hl
    pop  de
    pop  bc
    pop  af
    ret

; =========================================================================
; Remove_Tile_At_Player
; Overwrites Active_MapData[Row E, Col C] with current_sky_tile.
; =========================================================================
Remove_Tile_At_Player:
    push af
    push bc
    push de
    push hl

    or   a
    sbc  hl, hl
    ld   l, e

    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl

    ld   d, 0
    ld   e, c
    add  hl, de

    ld   de, Active_MapData
    add  hl, de

    ld   a, (current_sky_tile)
    ld   (hl), a

    pop  hl
    pop  de
    pop  bc
    pop  af
    ret