; =========================================================================
; File: gameOver.inc
; Description: Game Over scoreboard screen, performance rank evaluator, and
;              full run reset handler.
; =========================================================================

gameover_blink_timer:   db 0
gameover_half_tick:     db 0

; =========================================================================
; Show_Game_Over_Screen
; Displays Final Score, Coins Found, and Performance Rank, polling Enter,
; Space, or Joystick Fire at 60 Hz to start a fresh run.
; =========================================================================
Show_Game_Over_Screen:
    call Hide_All_Sprites

    xor  a
    ld   (bgm_current_part), a
    ld   (gameover_blink_timer), a
    ld   (gameover_half_tick), a
    ld   a, 1
    ld   (bgm_timer), a

    ; 1. Night/Cave backdrop (CLG only; avoid CLS so sprites stay active)
    SET_GCOL_BG_COL black
    SET_TXT_BG_COL black
    CLG

    ; 2. Title Banner centered at top (X=128, Y=10)
    Select_Buffer_8bit hudHeader
    Draw_Tile 128, 10

    ; 3. Game Over Heading (Row 6)
    SET_TXT_BG_COL black
    SET_TXT_COL bright_red
    TABTO 11, 6
    ld   hl, Gameover_String
    call print_string

    ; 4. Diorama Vignette standing on floor strip (Y=64 on floor Y=80)
    Select_Buffer_8bit gimpTile
    Draw_Tile 112, 64
    Select_Buffer_8bit playerTile
    Draw_Tile 152, 64
    Select_Buffer_8bit 61               ; Angry Red Blob frame
    Draw_Tile 192, 64

    Select_Buffer_8bit floorTile
    ld   b, 8
    ld   hl, 96
.go_floor_strip:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 80
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .go_floor_strip

    ; 5. Framed Dark Scoreboard Cabinet (Y=98..236)
    Draw_Filled_Rect 6, 98, 313, 236, bright_cyan
    Draw_Filled_Rect 8, 100, 311, 234, black

    ; Final Score (Row 14)
    SET_TXT_BG_COL black
    SET_TXT_COL bright_white
    TABTO 10, 14
    ld   hl, GO_Score_Label
    call print_string
    SET_TXT_COL bright_cyan
    ld   hl, (player_score)
    call Print_HL_4Digits

    ; Coins Found (Row 17)
    SET_TXT_COL bright_white
    TABTO 10, 17
    ld   hl, GO_Coins_Label
    call print_string
    SET_TXT_COL bright_cyan
    ld   a, (player_coins)
    call Print_A_Number

    ; Performance Rank (Row 24)
    call Get_Performance_Rank_Ptr
    SET_TXT_COL bright_yellow
    TABTO 11, 20
    call print_string

    ; Play Again Prompt: "Press [ - ] to Play" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToPlay_String
    call Init_Blinking_Spacebar

.gameover_loop:
    ; Wait 1 VBLANK (60 Hz) so inputs are polled every 16.6 ms
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   b, a
.go_wait_vb:
    ld   a, (ix + 0)
    cp   b
    jr   z, .go_wait_vb

    ; Poll Enter and Jump/Joystick Button 1 on every 60Hz tick
    ld   hl, bind_enter_byte
    call Check_Action_Key
    jr   nz, .restart_from_gameover

    call Check_Jump_Input
    jp   nz, .restart_from_gameover

    ; Pace BGM & blinking prompt at 30 Hz (every 2nd VBLANK)
    ld   a, (gameover_half_tick)
    xor  1
    ld   (gameover_half_tick), a
    jp   z, .gameover_loop

    call Update_Title_BGM
    call Update_Blinking_Spacebar
    jp   .gameover_loop

.restart_from_gameover:
    SET_TXT_BG_COL black
    SET_GCOL_BG_COL sky_blue
    CLG
    V_SYNC
    CLG

    ; Reset all run state variables
    xor  a
    ld   (player_coins), a
    ld   (world_coins_collected), a
    ld   (shroom_is_active), a
    
    ld a, (starting_world)
    ld (current_world_id), a

    ld   hl, 0
    ld   (player_score), hl

    ld   a, 1
    ld   (hud_is_active), a
    ld   (player_is_alive), a
    ld   (is_moving), a
    ld   (hud_delay_counter), a
    ld   (bgm_timer), a

    ld   a, 3
    ld   (player_lives_rem), a

    ld   a, 2
    ld   (player_saved_dir), a
    ld   a, 5
    ld   (anim_frame), a

    ld   hl, world_01_portals
    call Reset_World_Portals
    ld   hl, world_02_portals
    call Reset_World_Portals

    RESET_CHANNEL 1
    RESET_CHANNEL 2

    call Start_Fresh_World

    ; Resync VBLANK tick before resuming MainGameLoop
    push ix
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   (last_vblank_tick), a
    pop  ix

    jp   MainGameLoop

; -------------------------------------------------------------------------
; Get_Performance_Rank_Ptr
; Output: HL = Pointer to rank string based on coins collected & score
; -------------------------------------------------------------------------
Get_Performance_Rank_Ptr:
    ld   hl, (player_score)
    ld   de, 800
    or   a
    sbc  hl, de
    jr   nc, .rank_perfect

    ld   hl, (player_score)
    ld   de, 650
    or   a
    sbc  hl, de
    jr   nc, .rank_legend

    ld   hl, (player_score)
    ld   de, 300
    or   a
    sbc  hl, de
    jr   nc, .rank_great

    ld   hl, (player_score)
    ld   de, 150
    or   a
    sbc  hl, de
    jr   nc, .rank_not_bad

    ld   hl, Rank_Poor_String
    ret

.rank_not_bad:
    ld   hl, Rank_NotBad_String
    ret

.rank_great:
    ld   hl, Rank_Great_String
    ret

.rank_legend:
    ld   hl, Rank_Legend_String
    ret

.rank_perfect:
    ld   hl, Rank_Perfect_String
    ret

; =========================================================================
; Show_Victory_Screen
; Triggered upon reaching the Exit Shroom in World 1 (displayed as World 2).
; Celebrates reaching Auntie's house with an open-ended cliffhanger, shows
; Final Score, Coins Found, and Performance Rank, and allows replay.
; =========================================================================
Show_Victory_Screen:
    call Hide_All_Sprites

    xor  a
    ld   (bgm_current_part), a
    ld   (gameover_blink_timer), a
    ld   (gameover_half_tick), a
    ld   a, 1
    ld   (bgm_timer), a

    ; 1. Sunny Sky Top Band (Y=0..79) + Black Lower Cabinet
    SET_GCOL_BG_COL black
    SET_TXT_BG_COL black
    CLG
    Draw_Filled_Rect 0, 0, 319, 79, sky_blue

    ; Fluffy cloud strip at Y=2
    Select_Buffer_8bit cloudTile
    ld   b, 20
    ld   hl, 0
.win_cloud_strip:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 2
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .win_cloud_strip

    ; 2. Victory Banner (Row 3)
    SET_TXT_BG_COL sky_blue
    SET_TXT_COL bright_yellow
    TABTO 11, 3
    ld   hl, Win_Header_String
    call print_string

    ; 3. Safe Home Diorama at Y=64 on full grass strip Y=80
    Select_Buffer_8bit treeTopTile
    Draw_Tile 48, 32
    Select_Buffer_8bit treeMidTile
    Draw_Tile 48, 48
    Select_Buffer_8bit treeBotTile
    Draw_Tile 48, 64
    Select_Buffer_8bit bushFlowersTile
    Draw_Tile 80, 64
    Select_Buffer_8bit playerTile       ; Eddy safe at Auntie's!
    Draw_Tile 152, 64
    Select_Buffer_8bit coinTile
    Draw_Tile 192, 64
    Select_Buffer_8bit redAppleTile
    Draw_Tile 224, 64
    Select_Buffer_8bit signTile
    Draw_Tile 256, 64

    Select_Buffer_8bit floorTile
    ld   b, 20
    ld   hl, 0
.win_floor_strip:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 80
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .win_floor_strip

    ; 4. Framed Dark Victory Cabinet (Y=98..238)
    Draw_Filled_Rect 6, 98, 313, 238, bright_yellow
    Draw_Filled_Rect 8, 100, 311, 236, black

    ; Story Cliffhanger Lines (Rows 13, 15, 17)
    SET_TXT_BG_COL black
    SET_TXT_COL bright_white
    TABTO 3, 13
    ld   hl, Win_Line1_String
    call print_string

    TABTO 3, 15
    ld   hl, Win_Line2_String
    call print_string

    SET_TXT_COL bright_cyan
    TABTO 3, 17
    ld   hl, Win_Line3_String
    call print_string

    ; Final Score (Row 20)
    SET_TXT_COL bright_white
    TABTO 9, 20
    ld   hl, GO_Score_Label
    call print_string
    SET_TXT_COL bright_cyan
    ld   hl, (player_score)
    call Print_HL_4Digits

    ; Coins Found (Row 22)
    SET_TXT_COL bright_white
    TABTO 9, 22
    ld   hl, GO_Coins_Label
    call print_string
    SET_TXT_COL bright_cyan
    ld   a, (player_coins)
    call Print_A_Number

    ; Performance Rank (Row 24)
    call Get_Performance_Rank_Ptr
    SET_TXT_COL bright_yellow
    TABTO 11, 24
    call print_string

    ; Play Again Prompt: "Press [ - ] to Play" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToPlay_String
    call Init_Blinking_Spacebar

    ; Reuse the 60Hz input & BGM loop from Show_Game_Over_Screen!
    jp   .gameover_loop
