; =========================================================================
; File: scrolling_map.inc
; Description: Camera horizontal tracking (deadzone & clamping), retained
;              map rendering coordinator, VDP software sprite synchronization,
;              HUD dirty sync, and full viewport burst renderer.
; =========================================================================

; -------------------------------------------------------------------------
; Update_Camera
; Clamps 24-bit CamX_Pixels to [0..MAX_CAM_X] and derives CamX_Tile (/16)
; and CamX_SubTile (%16).
; -------------------------------------------------------------------------
Update_Camera:
    ld   hl, (CamX_Pixels)
    ld   de, MAX_CAM_X
    or   a
    sbc  hl, de
    jr   c, .CamWithinBounds

    ld   hl, MAX_CAM_X
    ld   (CamX_Pixels), hl

.CamWithinBounds:
    ld   hl, (CamX_Pixels)

    ld   a, l
    and  15
    ld   (CamX_SubTile), a

    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   a, l
    ld   (CamX_Tile), a
    ret

; -------------------------------------------------------------------------
; Smart_Render_Map
; Renders incremental terrain scroll/tile changes, updates all 17 software
; sprites in a single Update_GPU pass, and refreshes the top HUD bar.
; -------------------------------------------------------------------------
Smart_Render_Map:
    call Render_Retained
    ld   hl, (CamX_Pixels)
    ld   (Last_CamX_Pixels), hl

    call Update_Software_Sprites
    call Sync_Hud_Overlay
    ret

; =========================================================================
; Update_Software_Sprites
; Synchronizes VDP software sprites 0 (Eddy), 3..6 (Gimps), 7..10 (Blobs),
; and 11..16 (Platforms), then commits all changes with a single Update_GPU.
; =========================================================================
Update_Software_Sprites:
    push ix

    ; 1. Player (Sprite 0)
    ld   a, (player_is_alive)
    ld   c, playerSprite
    or   a
    jr   z, .hide_player_spr

    ld   a, (Player_Bitmap_ID)
    dec  a                      ; Bitmap 1..16 -> Sprite frame 0..15
    ld   b, a
    ld   hl, (Player_ScreenX)
    ld   de, (Player_ScreenY)
    call Sync_Single_SW_Sprite
    jr   .sync_gimps

.hide_player_spr:
    call Hide_Single_SW_Sprite

    ; 2. Gimp Enemies (Sprites 3..6)
.sync_gimps:
    ld   ix, Gimp_Pool
    ld   b, MAX_GIMPS
.uhs_gimp_loop:
    push bc
    ld   c, (ix + G_SPRITE_ID)
    ld   a, (ix + G_ACTIVE)
    or   a
    jr   z, .uhs_hide_gimp

    push bc
    call Resolve_Gimp_Bitmap    ; Bitmap 30..41
    pop  bc
    sub  30                     ; -> Sprite frame 0..11
    ld   b, a

    ld   hl, (ix + G_WORLD_X)
    ld   de, (CamX_Pixels)
    or   a
    sbc  hl, de
    ld   de, (ix + G_WORLD_Y)
    call Sync_Single_SW_Sprite
    jr   .uhs_next_gimp

.uhs_hide_gimp:
    call Hide_Single_SW_Sprite
.uhs_next_gimp:
    lea  ix, ix + GIMP_STRUCT_SIZE
    pop  bc
    djnz .uhs_gimp_loop

    ; 3. Blob Enemies (Sprites 7..10)
.sync_blobs:
    ld   ix, Blob_Pool
    ld   b, MAX_BLOBS
.uhs_blob_loop:
    push bc
    ld   c, (ix + B_SPRITE_ID)
    ld   a, (ix + B_ACTIVE)
    or   a
    jr   z, .uhs_hide_blob

    push bc
    call Resolve_Blob_Bitmap    ; Bitmap 50..61
    pop  bc
    sub  50                     ; -> Sprite frame 0..11
    ld   b, a

    ld   hl, (ix + B_WORLD_X)
    ld   de, (CamX_Pixels)
    or   a
    sbc  hl, de
    ld   de, (ix + B_WORLD_Y)
    call Sync_Single_SW_Sprite
    jr   .uhs_next_blob

.uhs_hide_blob:
    call Hide_Single_SW_Sprite
.uhs_next_blob:
    lea  ix, ix + BLOB_STRUCT_SIZE
    pop  bc
    djnz .uhs_blob_loop

    ; 4. Moving Platforms (Sprites 11..16)
.sync_plats:
    ld   ix, Platform_Pool
    ld   b, MAX_PLATFORMS
.uhs_plat_loop:
    push bc
    ld   c, (ix + P_SPRITE_ID)
    ld   a, (ix + P_ACTIVE)
    or   a
    jr   z, .uhs_hide_plat

    ld   b, 0
    ld   hl, (ix + P_WORLD_X)
    ld   de, (CamX_Pixels)
    or   a
    sbc  hl, de
    ld   de, (ix + P_WORLD_Y)
    call Sync_Single_SW_Sprite
    jr   .uhs_next_plat

.uhs_hide_plat:
    call Hide_Single_SW_Sprite
.uhs_next_plat:
    lea  ix, ix + PLAT_STRUCT_SIZE
    pop  bc
    djnz .uhs_plat_loop

    ; Single VDP composite update for all visible sprites
    Update_GPU

    pop  ix
    ret

; -------------------------------------------------------------------------
; Sync_Single_SW_Sprite
; Culls off-screen sprites and sends VDU visibility/frame/position updates
; only when state differs from Sprite_*_Cache.
; Inputs: C = Sprite ID (0..16), B = Frame Index, HL = Screen X, DE = Screen Y
; -------------------------------------------------------------------------
Sync_Single_SW_Sprite:
    push bc
    push de
    push hl

    ; Cull right edge (Screen X >= 320)
    ld   de, 320
    or   a
    sbc  hl, de
    jp   p, .cull_offscreen

    ; Cull left edge (Screen X <= -16)
    pop  hl
    push hl
    ld   de, 16
    add  hl, de
    bit  7, h
    jp   nz, .cull_offscreen

    ; Cull top HUD bar (Y < 16) or bottom edge (Y >= 240)
    pop  hl
    pop  de
    push de
    push hl
    bit  7, d
    jp   nz, .cull_offscreen
    ld   a, d
    or   a
    jp   nz, .cull_offscreen
    ld   a, e
    cp   16
    jp   c, .cull_offscreen
    cp   240
    jp   nc, .cull_offscreen

    pop  hl
    pop  de
    pop  bc
    ld   (tileX), hl
    ld   (tileY), de

    Select_Sprite_8bit c

    ; Show sprite if previously hidden
    ld   hl, Sprite_Visible_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   a, (hl)
    or   a
    jr   nz, .check_spr_frame
    ld   (hl), 1
    Show_Sprite

.check_spr_frame:
    ld   hl, Sprite_Frame_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   a, (hl)
    cp   b
    jr   z, .check_spr_pos
    ld   (hl), b
    Set_Sprite_Frame b

.check_spr_pos:
    ld   hl, Sprite_Y_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   a, (tileY)
    cp   (hl)
    jr   nz, .update_spr_pos

    ld   hl, Sprite_X_Cache
    ld   a, c
    add  a, a
    ld   e, a
    add  hl, de
    ld   de, (tileX)
    ld   a, (hl)
    cp   e
    jr   nz, .update_spr_pos
    inc  hl
    ld   a, (hl)
    cp   d
    ret  z

.update_spr_pos:
    ld   hl, Sprite_Y_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   a, (tileY)
    ld   (hl), a

    ld   hl, Sprite_X_Cache
    ld   a, c
    add  a, a
    ld   e, a
    add  hl, de
    ld   de, (tileX)
    ld   (hl), e
    inc  hl
    ld   (hl), d

    Move_Sprite_To (tileX), (tileY)
    ret

.cull_offscreen:
    pop  hl
    pop  de
    pop  bc
    ; Fall through to Hide_Single_SW_Sprite

; -------------------------------------------------------------------------
; Hide_Single_SW_Sprite
; Input: C = Sprite ID (0..16)
; -------------------------------------------------------------------------
Hide_Single_SW_Sprite:
    ld   hl, Sprite_Visible_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   a, (hl)
    or   a
    ret  z

    xor  a
    ld   (hl), a
    ld   hl, Sprite_Y_Cache
    add  hl, de
    ld   (hl), $FF
    Select_Sprite_8bit c
    Hide_Sprite
    ret

; -------------------------------------------------------------------------
; Hide_All_Sprites
; Hides all 17 sprites and invalidates Sprite_*_Cache entries.
; -------------------------------------------------------------------------
Hide_All_Sprites:
    ld   c, 0
    ld   b, 17
.has_loop:
    push bc
    Select_Sprite_8bit c
    Hide_Sprite
    ld   hl, Sprite_Visible_Cache
    ld   de, 0
    ld   e, c
    add  hl, de
    ld   (hl), 0
    ld   hl, Sprite_Frame_Cache
    add  hl, de
    ld   (hl), $FF
    ld   hl, Sprite_Y_Cache
    add  hl, de
    ld   (hl), $FF
    pop  bc
    inc  c
    djnz .has_loop
    ret

; -------------------------------------------------------------------------
; Sync_Hud_Overlay
; Redraws the top HUD bar (Y=0..15) only when Score, Coins, World, or Lives
; change (or when hud_dirty is forced).
; -------------------------------------------------------------------------
Sync_Hud_Overlay:
    ld   hl, (player_score)
    ld   de, (Last_Hud_Score)
    or   a
    sbc  hl, de
    jr   nz, .mark_hud_dirty

    ld   a, (player_coins)
    ld   hl, Last_Hud_Coins
    cp   (hl)
    jr   nz, .mark_hud_dirty

    ld   a, (current_world_id)
    ld   hl, Last_Hud_World
    cp   (hl)
    jr   nz, .mark_hud_dirty

    ld   a, (player_lives_rem)
    ld   hl, Last_Hud_Lives
    cp   (hl)
    jr   z, .check_hud_dirty

.mark_hud_dirty:
    ld   hl, (player_score)
    ld   (Last_Hud_Score), hl
    ld   a, (player_coins)
    ld   (Last_Hud_Coins), a
    ld   a, (current_world_id)
    ld   (Last_Hud_World), a
    ld   a, (player_lives_rem)
    ld   (Last_Hud_Lives), a

    ld   a, 1
    ld   (hud_dirty), a

.check_hud_dirty:
    ld   a, (hud_dirty)
    or   a
    ret  z

    xor  a
    ld   (hud_dirty), a

    call Hud_Overlay_Titles
    call Hud_Overlay_Values
    xor  a
    ld   (last_selected_tile), a
    ret

; =========================================================================
; Render_Visible_Window
; Full viewport seed: clears gameplay area (Y=16..239) to current_sky_col
; and draws visible non-sky tiles in VBLANK-paced batches to prevent VDP
; UART RX buffer overflow.
; =========================================================================
Render_Visible_Window:
    ld   iy, ram_buffer

    ; Clip graphics viewport to gameplay area (Y=16..239), CLG sky, reset VP
    ld   (iy + 0), 24
    ld   (iy + 1), 0
    ld   (iy + 2), 0
    ld   (iy + 3), 239
    ld   (iy + 4), 0
    ld   (iy + 5), 63
    ld   (iy + 6), 1
    ld   (iy + 7), 16
    ld   (iy + 8), 0
    ld   (iy + 9), 18
    ld   (iy + 10), 0
    ld   a, (current_sky_col)
    add  a, 128
    ld   (iy + 11), a
    ld   (iy + 12), 16
    ld   (iy + 13), 26
    lea  iy, iy + 14
    call .flush_rvw_chunk

    ld   a, (CamX_SubTile)
    or   a
    ld   a, VIEW_COLS
    jr   nz, .set_view_cols
    dec  a                      ; 20 columns cover X=0..319 when tile-aligned
.set_view_cols:
    ld   (.row_col_limit + 1), a
    ld   c, a

    ; Batch high-frequency terrain tiles first (1 bitmap select per type)
    ld   a, cloudTile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, floorTile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, wallTile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, wall1Tile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, greyTile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, caveWall1Tile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ld   a, caveWall2Tile
    call Buffer_Single_Tile_Type
    call .flush_rvw_chunk

    ; Draw remaining decorative, interactive & collectible tiles row-by-row
    ld   b, 1
.RowLoop:
    push bc

    ld   hl, Active_MapData
    ld   a, b
    ld   de, MAP_WIDTH
.RowOffsetLoop:
    add  hl, de
    dec  a
    jr   nz, .RowOffsetLoop

    ld   a, (CamX_Tile)
    ld   e, a
    ld   d, 0
    add  hl, de

    ld   d, 0
.ColLoop:
    push bc
    push de
    push hl

    ld   a, (hl)
    or   a
    jr   z, .NextCol
    cp   skyTile
    jr   z, .NextCol
    cp   cloudTile
    jr   z, .NextCol
    cp   floorTile
    jr   z, .NextCol
    cp   wallTile
    jr   z, .NextCol
    cp   wall1Tile
    jr   z, .NextCol
    cp   greyTile
    jr   z, .NextCol
    cp   caveWall1Tile
    jr   z, .NextCol
    cp   caveWall2Tile
    jr   z, .NextCol

    call Buffer_Tile_At_Grid_Pos

.NextCol:
    pop  hl
    pop  de
    pop  bc

    inc  hl
    inc  d
    ld   a, d
.row_col_limit:
    cp   VIEW_COLS
    jr   c, .ColLoop

    call .flush_rvw_chunk
    pop  bc
    inc  b
    ld   a, b
    cp   MAP_HEIGHT
    jr   c, .RowLoop
    ret

.flush_rvw_chunk:
    lea  hl, iy + 0
    ld   de, ram_buffer
    or   a
    sbc  hl, de
    ret  z
    push bc
    push hl
    pop  bc
    ld   hl, ram_buffer
    rst.lil $18
    ld   iy, ram_buffer

    push ix
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   b, a
.rvw_wait_vb:
    ld   a, (ix + 0)
    cp   b
    jr   z, .rvw_wait_vb
    pop  ix

    pop  bc
    ret

Buffer_Single_Tile_Type:
    ld   (.target_tile + 1), a
    ld   (last_selected_tile), a
    ld   (iy + 0), 23
    ld   (iy + 1), 27
    ld   (iy + 2), 0
    ld   (iy + 3), a
    lea  iy, iy + 4

    ld   b, 1
.SingleRowLoop:
    push bc

    ld   hl, Active_MapData
    ld   a, b
    ld   de, MAP_WIDTH
.SingleRowOffset:
    add  hl, de
    dec  a
    jr   nz, .SingleRowOffset

    ld   a, (CamX_Tile)
    ld   e, a
    ld   d, 0
    add  hl, de

    ld   d, 0
.SingleColLoop:
    ld   a, (hl)
.target_tile:
    cp   0
    jr   nz, .SingleNextCol

    push hl
    call Buffer_Tile_At_Grid_Pos
    pop  hl

.SingleNextCol:
    inc  hl
    inc  d
    ld   a, d
    cp   c
    jr   c, .SingleColLoop

    pop  bc
    inc  b
    ld   a, b
    cp   MAP_HEIGHT
    jr   c, .SingleRowLoop
    ret

Buffer_Tile_At_Grid_Pos:
    cp   coinTile
    jr   nz, .check_buf_portal
    ld   hl, (coin_frame_index)
    add  a, l
    jr   .buf_std_tile

.check_buf_portal:
    cp   portalTile
    jr   nz, .buf_std_tile
    ld   a, (portal_anim_frame)
    or   a
    ld   a, portalTile
    jr   z, .buf_std_tile
    ld   a, portalTile2

.buf_std_tile:
    push af
    push bc
    push de

    ld   hl, last_selected_tile
    cp   (hl)
    jr   z, .buf_skip_sel
    ld   (hl), a
    ld   (iy + 0), 23
    ld   (iy + 1), 27
    ld   (iy + 2), 0
    ld   (iy + 3), a
    lea  iy, iy + 4

.buf_skip_sel:
    ld   a, d
    ld   l, a
    ld   h, 0
    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl

    ld   a, (CamX_SubTile)
    ld   e, a
    ld   d, 0
    or   a
    sbc  hl, de

    ld   (iy + 0), 23
    ld   (iy + 1), 27
    ld   (iy + 2), 3
    ld   (iy + 3), l
    ld   (iy + 4), h

    ld   a, b
    ld   l, a
    ld   h, 0
    add  hl, hl
    add  hl, hl
    add  hl, hl
    add  hl, hl

    ld   (iy + 5), l
    ld   (iy + 6), h
    lea  iy, iy + 7

    pop  de
    pop  bc
    pop  af
    ret

; =========================================================================
; UpdateDeadZone
; Updates camera X when player crosses DEADZONE_LEFT (120) or DEADZONE_RIGHT
; (180), and computes Player_ScreenX / Player_ScreenY.
; =========================================================================
UpdateDeadZone:
    ld   hl, (Player_WorldX)
    ld   de, (CamX_Pixels)
    or   a
    sbc  hl, de
    ld   (Player_ScreenX), hl

    ld   de, DEADZONE_RIGHT
    or   a
    sbc  hl, de
    jr   c, .TestLeftDeadZone

    ld   hl, (Player_WorldX)
    ld   de, DEADZONE_RIGHT
    or   a
    sbc  hl, de

    ld   de, MAX_CAM_X
    or   a
    sbc  hl, de
    jr   c, .SaveCamRight

    ld   hl, MAX_CAM_X
    ld   (CamX_Pixels), hl
    jr   .FinishDeadZone

.SaveCamRight:
    add  hl, de
    ld   (CamX_Pixels), hl
    jr   .FinishDeadZone

.TestLeftDeadZone:
    ld   hl, (Player_WorldX)
    ld   de, DEADZONE_LEFT
    or   a
    sbc  hl, de
    jr   c, .ClampCamZero
    jr   z, .ClampCamZero

    ld   hl, (Player_ScreenX)
    ld   de, DEADZONE_LEFT
    or   a
    sbc  hl, de
    jr   nc, .FinishDeadZone

    ld   hl, (Player_WorldX)
    ld   de, DEADZONE_LEFT
    or   a
    sbc  hl, de
    jr   .SaveCamLeft

.ClampCamZero:
    ld   hl, 0

.SaveCamLeft:
    ld   (CamX_Pixels), hl

.FinishDeadZone:
    ld   hl, (Player_WorldX)
    ld   de, (CamX_Pixels)
    or   a
    sbc  hl, de
    ld   (Player_ScreenX), hl

    ld   hl, (Player_WorldY)
    ld   (Player_ScreenY), hl
    ret

; -------------------------------------------------------------------------
; Load_Next_World
; Advances from World 0 (Overworld) to World 1 (The Cave) with transition.
; -------------------------------------------------------------------------
Load_Next_World:
    ld   a, (current_world_id)
    or   a
    jr   nz, .beat_final_world

    ld   a, 1
    ld   (current_world_id), a

    call playPorting

    ld   hl, Trans_World2_String
    ld   c, 2
    ld   b, transition_duration + 60
    call Screen_Transition

    call Start_Fresh_World
    call Hide_All_Sprites
    ret

.beat_final_world:
    call playPorting
    jp   Show_Victory_Screen