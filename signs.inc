; =========================================================================
; File: signs.inc
; Description: Interactive signpost (127), Auntie Bunty (185), and Denis
;              the Miner (186) reader triggered by pressing UP in front of
;              them, displaying a portrait, speaker header, and 3 text lines.
; =========================================================================

SIGN_ENTRY_SIZE:    equ 5           ; db col, db row, dl text_ptr (3 bytes)

world_00_signs:
    db 2, 8
    .dl Bunty_W0_Start
    db 2, 12
    .dl Sign_W0_1
    db 5, 8
    .dl Sign_W0_2
    db 16, 3
    .dl Sign_W0_3
    db 18, 7
    .dl Sign_W0_4
    db 38, 8
    .dl Sign_W0_5
    db 78, 3
    .dl Sign_W0_6
    db 125, 12
    .dl Bunty_W0_End
    db 114, 9
    .dl Sign_W0_7
    db $FF

world_01_signs:
    db 1, 9
    .dl Denis_W1_Start
    db 5, 9
    .dl Sign_W1_1
    db 50, 3
    .dl Sign_W1_2
    db 111, 12
    .dl Sign_W1_3
    db 123, 12
    .dl Sign_W1_4
    db 124, 9
    .dl Denis_W1_End
    db $FF

active_dialog_tile: db signTile

; =========================================================================
; Check_Sign_Interaction
; Probes Eddy's center, left-center, and right-center for signTile (127),
; buntyTile (185), or denisTile (186).
; Output: Carry set (C) if a popup was opened, Carry clear (NC) if not.
; =========================================================================
Check_Sign_Interaction:
    ; Probe 1: Center (player_x + 8)
    ld   hl, (player_x)
    ld   bc, 8
    add  hl, bc
    call .probe_sign_x
    ret  c

    ; Probe 2: Left-center (player_x + 4)
    ld   hl, (player_x)
    ld   bc, 4
    add  hl, bc
    call .probe_sign_x
    ret  c

    ; Probe 3: Right-center (player_x + 12)
    ld   hl, (player_x)
    ld   bc, 12
    add  hl, bc
    ; Fall through into .probe_sign_x

.probe_sign_x:
    push hl                     ; Save Probed World X
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ex   de, hl                 ; DE = Center World Y
    pop  hl                     ; HL = Probed World X
    push hl

    call get_tile_at_coords
    cp   signTile               ; Tile ID 127
    jr   z, .valid_talk_tile
    cp   buntyTile              ; Tile ID 185
    jr   z, .valid_talk_tile
    cp   denisTile              ; Tile ID 186
    jr   nz, .probe_miss

.valid_talk_tile:
    ld   (active_dialog_tile), a

    ; Compute Grid Row E (0..14) from (player_y + 8)
    ld   hl, (player_y)
    ld   bc, 8
    add  hl, bc
    ld   a, l
    srl  a
    srl  a
    srl  a
    srl  a
    ld   e, a

    ; Compute Grid Column C (0..127) from Probed World X on stack
    pop  hl
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   c, l

    ; Select active world's sign/NPC table
    push ix
    ld   a, (current_world_id)
    or   a
    jr   nz, .use_w1_signs
    ld   ix, world_00_signs
    jr   .find_sign_loop
.use_w1_signs:
    ld   ix, world_01_signs

.find_sign_loop:
    ld   a, (ix + 0)
    cp   $FF
    jr   z, .sign_not_in_table

    cp   c
    jr   nz, .next_sign_entry
    ld   a, (ix + 1)
    cp   e
    jr   z, .found_sign

.next_sign_entry:
    lea  ix, ix + SIGN_ENTRY_SIZE
    jr   .find_sign_loop

.sign_not_in_table:
    pop  ix
    or   a
    ret

.probe_miss:
    pop  hl
    or   a
    ret

.found_sign:
    ld   hl, (ix + 2)           ; HL = Pointer to 3-line text block
    pop  ix
    call Show_Sign_Popup
    scf
    ret

; =========================================================================
; Show_Sign_Popup
; Draws a framed dialog window with speaker portrait & header + 3 lines.
; =========================================================================
Show_Sign_Popup:
    push hl
    call Hide_All_Sprites
    call playCoin

    ; Framed Dialog Window (X=16..303, Y=64..168)
    Draw_Filled_Rect 16, 64, 303, 168, bright_cyan
    Draw_Filled_Rect 18, 66, 301, 166, black

    ; Speaker Portrait Icon (127 = Signpost, 185 = Bunty, 186 = Denis)
    ld   a, (active_dialog_tile)
    Select_Buffer_8bit a
    Draw_Tile 24, 72

    ; Header Label (Row 9) matched to speaker tile
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    TABTO 4, 9

    ld   a, (active_dialog_tile)
    cp   buntyTile
    jr   z, .hdr_bunty
    cp   denisTile
    jr   z, .hdr_denis
    ld   hl, Sign_Header_String
    jr   .print_dlg_hdr
.hdr_bunty:
    ld   hl, Bunty_Header_String
    jr   .print_dlg_hdr
.hdr_denis:
    ld   hl, Denis_Header_String
.print_dlg_hdr:
    call print_string

    ; 3 Story Lines (Rows 12, 14, 16)
    pop  hl
    SET_TXT_COL bright_white

    TABTO 4, 12
    call print_string
    inc  hl

    TABTO 4, 14
    call print_string
    inc  hl

    TABTO 4, 16
    call print_string

    ; Dismiss Prompt: "Press [ - ] to Close" at Y=144 (Row 19, inside Y=166 border)
    ld   a, 144
    ld   hl, Space_ToClose_String
    call Init_Blinking_Spacebar

    ld   b, 18
    call Delay_Frames_Timer

    xor  a
    ld   (title_half_tick), a

.wait_sign_dismiss:
    V_SYNC

    ; Pace blinking Spacebar at 30 Hz (every 2nd VBLANK) to match menu speed
    ld   a, (title_half_tick)
    xor  1
    ld   (title_half_tick), a
    call nz, Update_Blinking_Spacebar

    ld   hl, bind_enter_byte
    call Check_Action_Key
    jr   nz, .close_sign_popup

    call Check_Jump_Input
    jr   z, .wait_sign_dismiss

.close_sign_popup:
    ld   b, 12
    call Delay_Frames_Timer

    ld   a, 2
    ld   (map_dirty), a
    ld   (hud_dirty), a
    ld   hl, $FFFFFF
    ld   (Last_CamX_Pixels), hl

    push ix
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   (last_vblank_tick), a
    pop  ix
    ret