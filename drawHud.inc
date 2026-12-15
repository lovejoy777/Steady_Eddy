; =========================================================================
; File: drawHud.inc
; Description: Top 16px HUD bar renderer (Score, World, Coins, Lives icons,
;              unlocked Portal Potions, and optional debug coin counters).
; =========================================================================

; -------------------------------------------------------------------------
; Hud_Overlay_Titles
; Clears the top 16px HUD strip (Y=0..15) and prints column headers.
; -------------------------------------------------------------------------
Hud_Overlay_Titles:
    ld   a, (hud_is_active)
    cp   $01
    ret  nz

    Draw_Filled_Rect 0, 0, 319, 15, black

    SET_TXT_COL bright_yellow
    SET_TXT_BG_COL black

    TABTO 1, 0
    ld   hl, Hud_Score_String
    call print_string

    TABTO 7, 0
    ld   hl, Hud_World_String
    call print_string

    TABTO 13, 0
    ld   hl, Hud_Coins_String
    call print_string
    ret

; -------------------------------------------------------------------------
; Hud_Overlay_Values
; Prints current Score, World number, Coins, Lives icons, and Bottle icons.
; -------------------------------------------------------------------------
Hud_Overlay_Values:
    SET_TXT_COL bright_white
    TABTO 1, 1
    ld   hl, (player_score)
    call Print_HL_4Digits

    TABTO 7, 1
    ld   a, (current_world_id)
    inc  a
    call Print_A_Number

    TABTO 13, 1
    ld   a, (player_coins)
    call Print_A_Number

; -------------------------------------------------------------------------
; show_hud_lives
; Draws 0..6 mini-Eddy life icons across X=152..212 (10px spacing).
; -------------------------------------------------------------------------
show_hud_lives:
    Draw_Filled_Rect 152, 0, 218, 15, black

    ld   a, (player_lives_rem)
    or   a
    jr   z, .finishlives

    cp   MAX_LIVES + 1
    jr   c, .lives_ok
    ld   a, MAX_LIVES
.lives_ok:
    ld   b, a
    Select_Buffer_8bit playerTile

    ld   hl, 152
    ld   (tileX), hl
    ld   hl, 0
    ld   (tileY), hl

.draw_life_loop:
    push bc
    Draw_Tile (tileX), (tileY)

    ld   hl, (tileX)
    ld   de, 10
    add  hl, de
    ld   (tileX), hl
    pop  bc
    djnz .draw_life_loop

.finishlives:
    ld   a, (debug_is_active)
    cp   $01
    jp   nz, .show_hud_bottles

    TABTO 32, 1
    ld   a, (shroom_coin_count)
    call Print_A_Number

    TABTO 36, 1
    ld   a, (world_coins_collected)
    call Print_A_Number
    ret

; -------------------------------------------------------------------------
; show_hud_bottles
; Draws unlocked portal potion icons in fixed slots:
;   Green (128) -> X=268, Yellow (129) -> X=278,
;   Blue (130)  -> X=288, Purple (131) -> X=298
; -------------------------------------------------------------------------
.show_hud_bottles:
    Draw_Filled_Rect 244, 0, 315, 15, black

    ld   ix, (current_portal_ptr)

.bottle_hud_loop:
    ld   a, (ix + PRT_BOTTLE_ID)
    cp   $FF
    jp   z, .finish_hud

    ld   b, a
    ld   a, (ix + PRT_ACTIVE)
    or   a
    jp   z, .next_hud_bottle

    ld   hl, 0
    ld   (tileY), hl

    ld   a, b
    cp   greenBottleTile
    jr   nz, .chk_yel_hud
    ld   hl, 268
    ld   (tileX), hl
    Select_Buffer_8bit greenBottleTile
    Draw_Tile (tileX), (tileY)
    jp   .next_hud_bottle

.chk_yel_hud:
    cp   yellowBottleTile
    jr   nz, .chk_blu_hud
    ld   hl, 278
    ld   (tileX), hl
    Select_Buffer_8bit yellowBottleTile
    Draw_Tile (tileX), (tileY)
    jr   .next_hud_bottle

.chk_blu_hud:
    cp   blueBottleTile
    jr   nz, .chk_pur_hud
    ld   hl, 288
    ld   (tileX), hl
    Select_Buffer_8bit blueBottleTile
    Draw_Tile (tileX), (tileY)
    jr   .next_hud_bottle

.chk_pur_hud:
    cp   purpleBottleTile
    jr   nz, .next_hud_bottle
    ld   hl, 298
    ld   (tileX), hl
    Select_Buffer_8bit purpleBottleTile
    Draw_Tile (tileX), (tileY)

.next_hud_bottle:
    lea  ix, ix + PORTAL_ENTRY_SIZE
    jp   .bottle_hud_loop

.finish_hud:
    ld   a, (debug_is_active)
    cp   $01
    ret  nz

    TABTO 32, 1
    ld   a, (shroom_coin_count)
    call Print_A_Number

    TABTO 36, 1
    ld   a, (world_coins_collected)
    call Print_A_Number
    ret