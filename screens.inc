; =========================================================================
; File: titleScreen.inc
; Description: Title menu loop with 5-option keyboard/joystick selector
;              (Tile 200), scenic diorama renderer, Story screen, 3-page
;              illustrated Instructions, [C] Credits, and world setup.
; =========================================================================

title_blink_timer:      db 0
title_half_tick:        db 0
spacebar_y:             db 208
spacebar_x:             db 128
menu_selection:         db 0        ; 0=Play, 1=Story, 2=Instructions, 3=Credits, 4=Mode

Menu_Cursor_Y_Table:
    .db 120, 144, 168, 192, 216

; =========================================================================
; Show_Title_Screen
; =========================================================================
Show_Options_Screen:
    SET_GCOL_BG_COL black
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    CLG
    CLS

    TABTO 10, 14
    ld   hl, Loading_String
    call print_string
    V_SYNC

    call Load_Assets

    xor  a
    ld   (bgm_current_part), a
    ld   (title_blink_timer), a
    ld   (title_half_tick), a
    ld   (menu_selection), a        ; Default cursor to Option 0: Play Game
    ld   a, 1
    ld   (bgm_timer), a

    call Draw_Title_Graphics

.title_loop:
    ; Wait 1 VBLANK (60 Hz) so inputs are polled every 16.6 ms
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   b, a
.title_wait_vb:
    ld   a, (ix + 0)
    cp   b
    jp   z, .title_wait_vb

    ; 1. Poll Up / Down (Keyboard Arrows or Joystick) for Menu Selector
    call Check_Up_Input
    jp   nz, .menu_move_up

    call Check_Down_Input
    jp   nz, .menu_move_down

    ; 2. Poll Space / Fire / Enter to activate selected menu option
    ld   hl, bind_enter_byte
    call Check_Action_Key
    jp   nz, .activate_selected_option

    call Check_Jump_Input
    jp   nz, .activate_selected_option

    ; 3. Poll direct keyboard shortcuts: [P], [S], [I], [C], [M], [1], [2]
    ld   hl, bind_play_byte
    call Check_Action_Key
    jp   nz, .start_game_pressed

    ld   hl, bind_story_byte
    call Check_Action_Key
    jp   nz, .open_story

    ld   hl, bind_instr_byte
    call Check_Action_Key
    jp   nz, .open_instructions

    ld   hl, bind_credits_byte
    call Check_Action_Key
    jp   nz, .open_credits

    ld   hl, bind_easy_byte
    call Check_Action_Key
    jp   nz, .toggle_easy_mode

    ld   hl, bind_w1_byte
    call Check_Action_Key
    jp   nz, .cheat_select_w1

    ld   hl, bind_w2_byte
    call Check_Action_Key
    jp   nz, .cheat_select_w2

    ; Pace BGM at 30 Hz (every 2nd VBLANK)
    ld   a, (title_half_tick)
    xor  1
    ld   (title_half_tick), a
    jp   z, .title_loop

    call Update_Title_BGM
    jp   .title_loop

; --- Menu Selector Navigation (with wrap-around rollover) ---
.menu_move_up:
    ld   a, (menu_selection)
    or   a
    jr   nz, .dec_menu_sel
    ld   a, 4                       ; Roll over from Option 0 -> Option 4
    jr   .apply_menu_sel
.dec_menu_sel:
    dec  a
    jr   .apply_menu_sel

.menu_move_down:
    ld   a, (menu_selection)
    inc  a
    cp   5
    jr   c, .apply_menu_sel
    xor  a                          ; Roll over from Option 4 -> Option 0

.apply_menu_sel:
    ld   (menu_selection), a
    call playCoin
    call Draw_Menu_Cursor
    ld   b, 12                      ; Debounce repeat rate
    call Delay_Frames_Timer
    jp   .title_loop

.activate_selected_option:
    ld   a, (menu_selection)
    or   a
    jp   z, .start_game_pressed     ; 0 = Play Game
    cp   1
    jp   z, .open_story             ; 1 = The Story
    cp   2
    jp   z, .open_instructions      ; 2 = Instructions
    cp   3
    jp   z, .open_credits           ; 3 = Credits
    jp   .toggle_easy_mode          ; 4 = Toggle Normal / Hard Mode

.start_game_pressed:
    call Show_Intro_Screen
    call Wait_For_Key_Release
    SET_TXT_BG_COL black
    SET_GCOL_BG_COL sky_blue
    CLG
    V_SYNC
    CLG
    ret

; =========================================================================
; Wait_For_Screen_Advance
; Non-blocking 60 Hz keyboard/joystick poll using sysvar_time (ix + 0)
; instead of V_SYNC, so the real Agon hardware never drops a key press
; while the VDP is busy.
; =========================================================================
Wait_For_Screen_Advance:
    xor  a
    ld   (title_half_tick), a

    ; Snapshot current VBLANK tick
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   (last_vblank_tick), a

    ; --- Phase 1: Wait until Space / Enter / Fire is released ---
.wait_release_loop:
    call .check_30hz_tick

    ld   hl, bind_enter_byte
    call Check_Action_Key
    jr   nz, .wait_release_loop

    call Check_Jump_Input
    jr   nz, .wait_release_loop

    ; --- Phase 2: Wait for a fresh press (polled continuously!) ---
.wait_press_loop:
    call .check_30hz_tick

    ld   hl, bind_enter_byte
    call Check_Action_Key
    ret  nz

    call Check_Jump_Input
    jr   z, .wait_press_loop
    ret

.check_30hz_tick:
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)                ; Current centisecond / VBLANK tick
    ld   hl, last_vblank_tick
    sub  (hl)
    cp   2                          ; Has 1 full 30 Hz interval (2 centiseconds) passed?
    ret  c

    ld   a, (ix + 0)
    ld   (hl), a                    ; Update last_vblank_tick

    call Update_Title_BGM
    call Update_Blinking_Spacebar
    ret

; -------------------------------------------------------------------------
; Wait_For_Key_Release
; Waits until Space / Enter / Fire is completely released before returning
; to the menu loop, preventing instant re-triggering of the same option.
; -------------------------------------------------------------------------
Wait_For_Key_Release:
.wkr_loop:
    ld   hl, bind_enter_byte
    call Check_Action_Key
    jr   nz, .wkr_loop

    call Check_Jump_Input
    jr   nz, .wkr_loop
    ret

; =========================================================================
; Draw_Menu_Cursor
; Erases the cursor column (X=72..87, Y=116..211) and draws Tile 200 at
; the currently selected option's Y coordinate.
; =========================================================================
Draw_Menu_Cursor:
    Draw_Filled_Rect 72, 120, 87, 231, black

    ld   a, (menu_selection)
    ld   hl, Menu_Cursor_Y_Table
    ld   e, a
    ld   d, 0
    add  hl, de
    ld   a, (hl)
    ld   l, a
    ld   h, 0
    ld   (tileY), hl

    Select_Buffer_8bit cursorTile
    Draw_Tile 72, (tileY)
    ret

; =========================================================================
; Show_Intro_Screen
; Displays Eddy's opening mission card before World 0 begins.
; =========================================================================
Show_Intro_Screen:
    SET_GCOL_BG_COL black
    CLG

    ; Outer Cyan & Inner Black Frame
    Draw_Filled_Rect 6, 16, 313, 224, bright_cyan
    Draw_Filled_Rect 8, 18, 311, 222, black

    ; Scenic Mini-Vignette at Y=56 on grass strip Y=72
    Select_Buffer_8bit treeTopTile
    Draw_Tile 64, 24
    Select_Buffer_8bit treeMidTile
    Draw_Tile 64, 40
    Select_Buffer_8bit treeBotTile
    Draw_Tile 64, 56
    Select_Buffer_8bit playerTile
    Draw_Tile 128, 56
    Select_Buffer_8bit buntyTile
    Draw_Tile 160, 56
    Select_Buffer_8bit signTile
    Draw_Tile 192, 56
    Select_Buffer_8bit bushFlowersTile
    Draw_Tile 224, 56

    Select_Buffer_8bit floorTile
    ld   b, 14
    ld   hl, 48
.intro_floor_loop:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 72
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .intro_floor_loop

    ; Story Heading (Row 12)
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 6, 12
    ld   hl, Intro_Title_String
    call print_string

    ; Story Lines (Rows 15, 17, 19, 21)
    SET_TXT_COL bright_white
    TABTO 4, 15
    ld   hl, Intro_Line1_String
    call print_string

    TABTO 4, 17
    ld   hl, Intro_Line2_String
    call print_string

    TABTO 4, 19
    ld   hl, Intro_Line3_String
    call print_string

    TABTO 4, 21
    ld   hl, Intro_Line4_String
    call print_string

    ; "Press [ - ] to Play" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToPlay_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance
    ret



.open_story:
    call Show_Story_Screen
    call Draw_Title_Graphics
    call Wait_For_Key_Release
    jp   .title_loop

.open_instructions:
    call Show_Instructions_Screen
    call Draw_Title_Graphics
    call Wait_For_Key_Release
    jp   .title_loop

.open_credits:
    call Show_Credits_Screen
    call Draw_Title_Graphics
    call Wait_For_Key_Release
    jp   .title_loop

.toggle_easy_mode:
    ld   a, (easy_mode_active)
    xor  1
    ld   (easy_mode_active), a
    call playCoin
    call Draw_Title_Mode_Line
    ld   b, 15
    call Delay_Frames_Timer
    jp   .title_loop

.cheat_select_w1:
    xor  a                      ; 0 = World 1
    ld   (starting_world), a
    ld   a, 1
    ld   (cheat_world_active), a
    call playCoin
    call Draw_Title_World_Cheat
    ld   b, 15
    call Delay_Frames_Timer
    jp   .title_loop

.cheat_select_w2:
    ld   a, 1                   ; 1 = World 2
    ld   (starting_world), a
    ld   (cheat_world_active), a
    call playCoin
    call Draw_Title_World_Cheat
    ld   b, 15
    call Delay_Frames_Timer
    jp   .title_loop

; =========================================================================
; Draw_Title_Graphics
; Draws the top sky/cloud diorama + framed 5-option arcade menu cabinet
; with selector cursor (Tile 200) and key icons (P, S, I, C, M).
; =========================================================================
Draw_Title_Graphics:
    ; 1. Upper sky band (Y=0..79)
    SET_GCOL_BG_COL black
    CLG
    Draw_Filled_Rect 0, 0, 319, 79, sky_blue

    ; 2. Fluffy cloud row across top (Y=2)
    Select_Buffer_8bit cloudTile
    ld   b, 20
    ld   hl, 0
.cloud_strip:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 2
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .cloud_strip

    ; 3. Title Header Banner (64x32 centered at X=128, Y=24)
    Select_Buffer_8bit hudHeader
    Draw_Tile 128, 24

    ; 4. Scenic Diorama at Y=64 standing on full-width floor strip (Y=80)
    Select_Buffer_8bit treeTopTile
    Draw_Tile 16, 32
    Select_Buffer_8bit treeMidTile
    Draw_Tile 16, 48
    Select_Buffer_8bit treeBotTile
    Draw_Tile 16, 64
    Select_Buffer_8bit bushFlowersTile
    Draw_Tile 32, 64

    Select_Buffer_8bit playerTile
    Draw_Tile 64, 64
    Select_Buffer_8bit buntyTile
    Draw_Tile 88, 64
    Select_Buffer_8bit denisTile
    Draw_Tile 112, 64
    Select_Buffer_8bit coinTile
    Draw_Tile 144, 64
    Select_Buffer_8bit greenBottleTile
    Draw_Tile 168, 64
    Select_Buffer_8bit shroomTile
    Draw_Tile 200, 64

    Select_Buffer_8bit gimpTile
    Draw_Tile 240, 64
    Select_Buffer_8bit 50               ; Blob idle frame 0
    Draw_Tile 264, 64
    Select_Buffer_8bit ladder3Tile
    Draw_Tile 296, 48
    Select_Buffer_8bit ladder1Tile
    Draw_Tile 296, 64

    ; Full-width grass floor strip across Y=80 (20 tiles: X=0..304)
    Select_Buffer_8bit floorTile
    ld   b, 20
    ld   hl, 0
.floor_strip:
    push bc
    push hl
    ld   (tileX), hl
    Draw_Tile (tileX), 80
    pop  hl
    ld   de, 16
    add  hl, de
    pop  bc
    djnz .floor_strip

    ; 5. Framed Dark Menu Cabinet (Y=98..236)
    Draw_Filled_Rect 6, 98, 313, 236, bright_cyan
    Draw_Filled_Rect 8, 100, 311, 234, black

    ; Header: "-Select an option with Space/Fire-" (34 chars -> Col 3, Row 13)
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 3, 13
    ld   hl, Menu_Header_String
    call print_string

    ; Option 0: [P] Play Game (Key Y=120..135, Text Row 16 = Y=128..135)
    Select_Buffer_8bit keyPTile
    Draw_Tile 96, 120
    ;SET_TXT_COL bright_white
    TABTO 15, 16
    ld   hl, Menu_Opt1_String
    call print_string

    ; Option 1: [S] The Story (Key Y=144..159, Text Row 19 = Y=152..159)
    Select_Buffer_8bit keySTile
    Draw_Tile 96, 144
    TABTO 15, 19
    ld   hl, Menu_Opt2_String
    call print_string

    ; Option 2: [I] Instructions (Key Y=168..183, Text Row 22 = Y=176..183)
    Select_Buffer_8bit keyITile
    Draw_Tile 96, 168
    TABTO 15, 22
    ld   hl, Menu_Opt3_String
    call print_string

    ; Option 3: [C] Credits (Key Y=192..207, Text Row 25 = Y=200..207)
    Select_Buffer_8bit keyCTile
    Draw_Tile 96, 192
    TABTO 15, 25
    ld   hl, Menu_Opt4_String
    call print_string

    ; Option 4: [M] Mode: Normal / Hard (Key Y=216..231, Text Row 28 = Y=224..231)
    call Draw_Title_Mode_Line

    ; Draw selector cursor (Tile 200) beside active option
    call Draw_Menu_Cursor

    ; World cheat badge (Row 28)
    call Draw_Title_World_Cheat
    ret

; =========================================================================
; Show_Story_Screen
; =========================================================================
Show_Story_Screen:

    SET_GCOL_BG_COL black
    CLG

    Draw_Filled_Rect 6, 12, 313, 228, bright_cyan
    Draw_Filled_Rect 8, 14, 311, 226, black

    Select_Buffer_8bit hudHeader
    Draw_Tile 128, 18

    ; Cast Lineup: Eddy, Auntie Bunty, Denis the Miner, Gimp
    Select_Buffer_8bit playerTile
    Draw_Tile 88, 56
    Select_Buffer_8bit buntyTile
    Draw_Tile 128, 56
    Select_Buffer_8bit denisTile
    Draw_Tile 168, 56
    Select_Buffer_8bit gimpTile
    Draw_Tile 208, 56

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 11, 10
    ld   hl, Story_Header_String
    call print_string

    SET_TXT_COL bright_white
    TABTO 3, 12
    ld   hl, Story_Line1_String
    call print_string

    TABTO 3, 14
    ld   hl, Story_Line2_String
    call print_string

    TABTO 3, 16
    ld   hl, Story_Line3_String
    call print_string

    TABTO 3, 18
    ld   hl, Story_Line4_String
    call print_string

    TABTO 3, 20
    ld   hl, Story_Line5_String
    call print_string

    SET_TXT_COL bright_green
    TABTO 2, 22
    ld   hl, Story_Line6_String
    call print_string

    ; "Press [ - ] to Return" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToReturn_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance
    ret

; =========================================================================
; Show_Instructions_Screen
; 3-page illustrated guide:
;   Page 1: Controls (Arrows, Ladders/Talk, Spacebar Jump)
;   Page 2: Friends & Guides (Eddy, Bunty, Denis, Signposts)
;   Page 3: Dangers & Magic (Gimps, Blobs, Coins, Potions, Portals)
; =========================================================================
Show_Instructions_Screen:
    ; --- PAGE 1: CONTROLS (1/3) ---
    SET_GCOL_BG_COL black
    CLG

    Draw_Filled_Rect 6, 12, 313, 228, bright_cyan
    Draw_Filled_Rect 8, 14, 311, 226, black

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 9, 3
    ld   hl, Instr_P1_Header
    call print_string

    ; Row 7-8: Left & Right Arrow Key Tiles
    Select_Buffer_8bit keyArrowLeftTile
    Draw_Tile 16, 56
    Select_Buffer_8bit keyArrowRightTile
    Draw_Tile 34, 56
    SET_TXT_COL bright_cyan
    TABTO 7, 7
    ld   hl, Instr_Move_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 7, 8
    ld   hl, Instr_Move_Txt
    call print_string

    ; Row 12-13: Up & Down Arrow Key Tiles
    Select_Buffer_8bit keyArrowUpTile
    Draw_Tile 16, 96
    Select_Buffer_8bit keyArrowDownTile
    Draw_Tile 34, 96
    SET_TXT_COL bright_green
    TABTO 7, 12
    ld   hl, Instr_Climb_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 7, 13
    ld   hl, Instr_Climb_Txt
    call print_string

    ; Row 17-18: Spacebar Key Tiles (Left + Right)
    Select_Buffer_8bit keyLeftideSpaceTile
    Draw_Tile 16, 136
    Select_Buffer_8bit keyRightideSpaceTile
    Draw_Tile 32, 136
    SET_TXT_COL bright_yellow
    TABTO 7, 17
    ld   hl, Instr_Jump_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 7, 18
    ld   hl, Instr_Jump_Txt
    call print_string

    ; "Press [ - ] for Page 2" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_Page2_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance

    ; --- PAGE 2: FRIENDS & GUIDES (2/3) ---
    SET_GCOL_BG_COL black
    CLG

    Draw_Filled_Rect 6, 12, 313, 228, bright_cyan
    Draw_Filled_Rect 8, 14, 311, 226, black

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 10, 3
    ld   hl, Instr_P2_Header
    call print_string

    ; Row 6-7: Eddy (Tile 145)
    Select_Buffer_8bit playerTile
    Draw_Tile 16, 48
    SET_TXT_COL bright_yellow
    TABTO 5, 6
    ld   hl, Instr_Eddy_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 7
    ld   hl, Instr_Eddy_Txt
    call print_string

    ; Row 10-11: Auntie Bunty (Tile 185)
    Select_Buffer_8bit buntyTile
    Draw_Tile 16, 80
    SET_TXT_COL bright_magenta
    TABTO 5, 10
    ld   hl, Instr_Bunty_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 11
    ld   hl, Instr_Bunty_Txt
    call print_string

    ; Row 14-15: Denis the Miner (Tile 186)
    Select_Buffer_8bit denisTile
    Draw_Tile 16, 112
    SET_TXT_COL bright_cyan
    TABTO 5, 14
    ld   hl, Instr_Denis_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 15
    ld   hl, Instr_Denis_Txt
    call print_string

    ; Row 18-19: Signposts (Tile 127)
    Select_Buffer_8bit signTile
    Draw_Tile 16, 144
    SET_TXT_COL bright_green
    TABTO 5, 18
    ld   hl, Instr_Sign_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 19
    ld   hl, Instr_Sign_Txt
    call print_string

    ; "Press [ - ] for Page 3" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_Page3_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance

    ; --- PAGE 3: DANGERS, COINS & MAGIC (3/3) ---
    SET_GCOL_BG_COL black
    CLG

    Draw_Filled_Rect 6, 12, 313, 228, bright_cyan
    Draw_Filled_Rect 8, 14, 311, 226, black

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 3, 3
    ld   hl, Instr_P3_Header
    call print_string

    ; Row 5-6: Gimps (Tile 146)
    Select_Buffer_8bit gimpTile
    Draw_Tile 16, 40
    SET_TXT_COL bright_red
    TABTO 5, 5
    ld   hl, Instr_Gimp_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 6
    ld   hl, Instr_Gimp_Txt
    call print_string

    ; Row 9-10: Blobs (Buffer 50)
    Select_Buffer_8bit 50
    Draw_Tile 16, 72
    SET_TXT_COL bright_green
    TABTO 5, 9
    ld   hl, Instr_Blob_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 10
    ld   hl, Instr_Blob_Txt
    call print_string

    ; Row 13-14: Coins (Tile 132)
    Select_Buffer_8bit coinTile
    Draw_Tile 16, 104
    SET_TXT_COL bright_yellow
    TABTO 5, 13
    ld   hl, Instr_Coin_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 14
    ld   hl, Instr_Coin_Txt
    call print_string

    ; Row 17-18: Potions (Tile 128)
    Select_Buffer_8bit greenBottleTile
    Draw_Tile 16, 136
    SET_TXT_COL bright_magenta
    TABTO 5, 17
    ld   hl, Instr_Pot_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 18
    ld   hl, Instr_Pot_Txt
    call print_string

    ; Row 21-22: Portals (Tile 161)
    Select_Buffer_8bit portalTile
    Draw_Tile 16, 168
    SET_TXT_COL bright_cyan
    TABTO 5, 21
    ld   hl, Instr_Port_Hdr
    call print_string
    SET_TXT_COL bright_white
    TABTO 5, 22
    ld   hl, Instr_Port_Txt
    call print_string

    ; "Press [ - ] to Return" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToReturn_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance
    ret

; =========================================================================
; Show_Credits_Screen
; =========================================================================
Show_Credits_Screen:

    SET_GCOL_BG_COL black
    CLG

    Draw_Filled_Rect 6, 12, 313, 228, bright_cyan
    Draw_Filled_Rect 8, 14, 311, 226, black

    Select_Buffer_8bit hudHeader
    Draw_Tile 128, 20

    Select_Buffer_8bit playerTile
    Draw_Tile 104, 58
    Select_Buffer_8bit coinTile
    Draw_Tile 136, 58
    Select_Buffer_8bit gimpTile
    Draw_Tile 168, 58
    Select_Buffer_8bit shroomTile
    Draw_Tile 200, 58

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 14, 10
    ld   hl, Cred_Header_String
    call print_string

    SET_TXT_COL bright_white
    TABTO 2, 13
    ld   hl, Cred_Line1_String
    call print_string

    SET_TXT_COL bright_white
    TABTO 2, 15
    ld   hl, Cred_Line2_String
    call print_string

    SET_TXT_COL red
    TABTO 2, 17
    ld   hl, Cred_Line3_String
    call print_string

    SET_TXT_COL bright_white
    TABTO 2, 19
    ld   hl, Cred_Line4_String
    call print_string

    SET_TXT_COL bright_white
    TABTO 2, 21
    ld   hl, Cred_Line5_String
    call print_string

    ; "Press [ - ] to Return" at Y=208 (Row 27)
    ld   a, 208
    ld   hl, Space_ToReturn_String
    call Init_Blinking_Spacebar

    call Wait_For_Screen_Advance
    ret


; =========================================================================
; Init_Blinking_Spacebar / Update_Blinking_Spacebar
; Renders "Press [ - ] <suffix>" centered horizontally at Y=(spacebar_y):
;   - "Press" printed at Col 10 (X=80..119)
;   - 32x16 Spacebar (tiles 191 + 192) blinking at X=128..159
;   - <suffix> (HL) printed at Col 21 (X=168+)
; Inputs for Init_Blinking_Spacebar:
;   A  = Top Y pixel coordinate (use multiple of 8: 192 or 208)
;   HL = Pointer to suffix string ("to Play", "to Return", "for Page 2", etc.)
; =========================================================================
Init_Blinking_Spacebar:
    ld   (spacebar_y), a
    ld   a, 128
    ld   (spacebar_x), a
    xor  a
    ld   (title_blink_timer), a

    ; Convert Y pixel coordinate into text row (Y >> 3) + 1 (bottom 8px of 16px tile)
    ld   a, (spacebar_y)
    srl  a
    srl  a
    srl  a
    inc  a
    ld   e, a
    push de                     ; Save Row E
    push hl                     ; Save Suffix String Pointer

    ; Print "Press" at Col 10, Row E
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    ld   a, 31                  ; VDU 31, col, row
    rst.lil $10
    ld   a, 10
    rst.lil $10
    ld   a, e
    rst.lil $10
    ld   hl, Space_Press_String
    call print_string

    ; Restore Suffix Pointer (HL) and Row (E), then print suffix at Col 21
    pop  hl
    pop  de
    ld   a, 31                  ; VDU 31, col, row
    rst.lil $10
    ld   a, 21
    rst.lil $10
    ld   a, e
    rst.lil $10
    call print_string

    jr   .draw_sb_now

Update_Blinking_Spacebar:
    ld   a, (title_blink_timer)
    inc  a
    ld   (title_blink_timer), a
    and  $3F                    ; Half-speed blink cycle (64 ticks ~ 2.1s)
    jr   z, .draw_sb_now
    cp   $24                    ; Visible for 36 ticks, hidden for 28 ticks
    jp   z, .erase_sb_now
    ret

.draw_sb_now:
    ld   a, (spacebar_y)
    ld   l, a
    ld   h, 0
    ld   (tileY), hl

    ld   a, (spacebar_x)
    ld   l, a
    ld   h, 0
    ld   (tileX), hl
    Select_Buffer_8bit keyLeftideSpaceTile
    Draw_Tile (tileX), (tileY)

    ld   hl, (tileX)
    ld   de, 16
    add  hl, de
    ld   (tileX), hl
    Select_Buffer_8bit keyRightideSpaceTile
    Draw_Tile (tileX), (tileY)
    ret

.erase_sb_now:
    ld   a, (spacebar_x)
    ld   c, a                   ; C = X1
    add  a, 31
    ld   d, a                   ; D = X2
    ld   a, (spacebar_y)
    ld   e, a                   ; E = Y1
    add  a, 15
    ld   b, a                   ; B = Y2

    ; GCOL 0, black
    ld   a, 18
    rst.lil $10
    xor  a
    rst.lil $10
    ld   a, black
    rst.lil $10

    ; PLOT 4 (Move X1,Y1), PLOT 101 (Filled Rectangle to X2,Y2)
    ld   a, 25
    rst.lil $10
    ld   a, 4
    rst.lil $10
    ld   a, c
    rst.lil $10
    xor  a
    rst.lil $10
    ld   a, e
    rst.lil $10
    xor  a
    rst.lil $10

    ld   a, 25
    rst.lil $10
    ld   a, 101
    rst.lil $10
    ld   a, d
    rst.lil $10
    xor  a
    rst.lil $10
    ld   a, b
    rst.lil $10
    xor  a
    rst.lil $10
    ret

; -------------------------------------------------------------------------
; Draw_Title_Mode_Line
; Draws Option 4: [M] Mode: Normal / Hard aligned beneath [C] Credits:
;   - X=96, Y=196   : keyMTile (16x16 icon)
;   - Col 15, Row 25: "Mode: " in bright_white
;   - Col 21, Row 25: "Normal" (bright_green) or "Hard  " (bright_red)
; -------------------------------------------------------------------------
Draw_Title_Mode_Line:
    Select_Buffer_8bit keyMTile
    Draw_Tile 96, 216

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 15, 28
    ld   hl, Title_Mode_Label_String
    call print_string

    ld   a, (easy_mode_active)
    or   a
    jr   nz, .print_easy_mode

    SET_TXT_COL bright_red
    ld   hl, Title_Mode_Norm_String
    call print_string
    ret

.print_easy_mode:
    SET_TXT_COL bright_green
    ld   hl, Title_Mode_Easy_String
    call print_string
    ret

; -------------------------------------------------------------------------
; Draw_Title_World_Cheat
; Only when cheat_world_active == 1, prints "W1" or "W2" in the bottom-right
; corner just inside the cyan border (Col 36, Row 28).
; -------------------------------------------------------------------------
Draw_Title_World_Cheat:
    ld   a, (cheat_world_active)
    or   a
    ret  z

    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 36, 28
    ld   a, 'W'
    rst.lil $10
    ld   a, (starting_world)
    add  a, '1'
    rst.lil $10
    ret

; =========================================================================
; Start_Fresh_World, load_world_data & InitWorldData
; =========================================================================
Start_Fresh_World:
    push ix

    ld   a, (current_world_id)
    ld   c, a
    add  a, a
    add  a, c
    ld   hl, 0
    ld   l, a
    ld   de, World_Data_Table
    add  hl, de
    ld   ix, (hl)

    ld   hl, (ix + 21)
    ld   (current_world_ptr), hl
    ld   de, Active_MapData
    ld   bc, MAP_WIDTH * MAP_HEIGHT
    ldir

    ld   hl, (ix + 18)
    call Reset_World_Portals

    pop  ix

load_world_data:
    ld   a, (current_world_id)
    ld   c, a
    add  a, a
    add  a, c

    ld   hl, 0
    ld   l, a
    ld   de, World_Data_Table
    add  hl, de
    ld   hl, (hl)

    call InitWorldData

    ld   a, 2
    ld   (map_dirty), a
    ld   (hud_dirty), a
    ld   hl, $FFFFFF
    ld   (Last_CamX_Pixels), hl
    call Hide_All_Sprites
    ret

InitWorldData:
    push ix
    push hl
    pop  ix

    ld   hl, 0
    ld   (CamX_Pixels), hl
    xor  a
    ld   (CamX_Tile), a
    ld   (CamX_SubTile), a

    ld   (PlayerYVel), a
    ld   (IsOnLadder), a
    ld   (IsGrounded), a
    ld   (IsOnPlatform), a
    ld   (shroom_is_active), a
    ld   (fall_start_y), hl

    ld   de, 0
    ld   e, (ix + 0)
    ld   d, (ix + 1)
    ld   (player_x), de

    ld   de, 0
    ld   e, (ix + 2)
    ld   d, (ix + 3)
    ld   (player_y), de

    ld   de, 0
    ld   e, (ix + 4)
    ld   d, (ix + 5)
    ld   (shroom_spawn_x), de

    ld   de, 0
    ld   e, (ix + 6)
    ld   d, (ix + 7)
    ld   (shroom_spawn_y), de

    ld   a, (ix + 8)
    ld   (shroom_coin_count), a

    ld   a, (ix + 24)
    ld   (current_sky_col), a
    ld   a, (ix + 25)
    ld   (current_sky_tile), a
    ld   a, (ix + 26)
    ld   (current_platform_tile), a

    ld   hl, (ix + 9)
    call Init_World_Platforms

    ld   hl, (ix + 12)
    call Init_World_Gimps

    ld   hl, (ix + 15)
    call Init_World_Blobs

    ld   hl, (ix + 18)
    call Init_World_Portals

    pop  ix
    ret