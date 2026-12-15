; =========================================================================
; File: mainSubs.inc
; Description: Display initialization, 128-column map tile lookup,
;              text/number printing helpers, VBLANK delay timer, and
;              black-curtain screen transitions.
; =========================================================================

; -------------------------------------------------------------------------
; Init_Display
; Configures VDP Mode 8 (320x240, 64 colors, single retained page) with
; unscaled pixel coordinates and hidden text cursor.
; -------------------------------------------------------------------------
Init_Display:
    SET_MODE 8
    HIDE_CURSOR
    SET_NONSCALED_GRAPHICS
    SET_GCOL_BG_COL sky_blue
    SET_GCOL_COL bright_white
    CLS
    CLG
    ret

; =========================================================================
; get_tile_at_coords
; Looks up the map tile ID at a 24-bit world pixel coordinate.
; Inputs:
;   HL = World X (0..2047)
;   DE = World Y (0..239)
; Output:
;   A  = Tile ID from Active_MapData (returns floorTile if out of bounds)
; =========================================================================
get_tile_at_coords:
    push hl
    push de
    push bc

    ; 1. Compute horizontal tile column (World X / 16)
    bit  7, h                   ; Negative X underflow check
    jr   nz, .out_of_bounds

    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    srl  h
    rr   l
    ld   b, l                   ; B = Column index (0..127)

    ld   a, b
    cp   MAP_WIDTH
    jr   nc, .out_of_bounds

    ; 2. Compute vertical tile row (World Y / 16)
    ld   a, e
    cp   240
    jr   nc, .out_of_bounds

    srl  a
    srl  a
    srl  a
    srl  a
    ld   c, a                   ; C = Row index (0..14)

    ; 3. Compute Active_MapData + (Row * 128) + Col
    or   a
    sbc  hl, hl
    ld   l, c
    add  hl, hl                 ; * 2
    add  hl, hl                 ; * 4
    add  hl, hl                 ; * 8
    add  hl, hl                 ; * 16
    add  hl, hl                 ; * 32
    add  hl, hl                 ; * 64
    add  hl, hl                 ; * 128

    ld   e, b
    ld   d, 0
    add  hl, de

    ld   de, Active_MapData
    add  hl, de
    ld   a, (hl)

    pop  bc
    pop  de
    pop  hl
    ret

.out_of_bounds:
    ld   a, floorTile
    pop  bc
    pop  de
    pop  hl
    ret

; -------------------------------------------------------------------------
; print_string
; Prints a null-terminated ASCII string pointed to by HL.
; -------------------------------------------------------------------------
print_string:
    ld   a, (hl)
    or   a
    ret  z
    rst.lil $10
    inc  hl
    jr   print_string

; -------------------------------------------------------------------------
; Print_A_Number
; Prints an 8-bit unsigned integer in A as 3 zero-padded digits (000..255).
; -------------------------------------------------------------------------
Print_A_Number:
    ld   b, '0'
.h_loop:
    cp   100
    jr   c, .h_done
    sub  100
    inc  b
    jr   .h_loop
.h_done:
    ld   c, a
    ld   a, b
    rst.lil $10
    ld   a, c
    ld   b, '0'
.t_loop:
    cp   10
    jr   c, .t_done
    sub  10
    inc  b
    jr   .t_loop
.t_done:
    ld   c, a
    ld   a, b
    rst.lil $10
    ld   a, c
    add  a, '0'
    rst.lil $10
    ret

; -------------------------------------------------------------------------
; Print_HL_4Digits
; Prints a 16-bit unsigned integer in HL as 4 zero-padded digits (0000..9999).
; -------------------------------------------------------------------------
Print_HL_4Digits:
    ld   de, 1000
    call .print_4digit
    ld   de, 100
    call .print_4digit
    ld   de, 10
    call .print_4digit
    ld   a, l
    add  a, '0'
    rst.lil $10
    ret

.print_4digit:
    ld   b, '0'
.digit_loop:
    or   a
    sbc  hl, de
    jr   c, .digit_done
    inc  b
    jr   .digit_loop
.digit_done:
    add  hl, de
    ld   a, b
    rst.lil $10
    ret

; =========================================================================
; Delay_Frames_Timer
; Synchronously waits B 60Hz VBLANK ticks via MOS sysvar_time without
; sending extra VDU traffic.
; Input: B = Delay length in 60Hz VBLANKs (60 = 1.0 second)
; =========================================================================
Delay_Frames_Timer:
    push ix
    push bc
    ld   a, $08
    rst.lil $08                 ; IX = Pointer to MOS sysvars
    pop  bc
.delay_loop:
    ld   a, (ix + 0)
    ld   c, a
.wait_one_vblank:
    ld   a, (ix + 0)
    cp   c
    jr   z, .wait_one_vblank
    djnz .delay_loop
    pop  ix
    ret

; =========================================================================
; Screen_Transition
; Hides all sprites, clears screen to black, displays a centered yellow
; banner message, holds for B VBLANKs, and resyncs last_vblank_tick.
; Inputs:
;   HL = Null-terminated message string
;   C  = Text X column (0..39)
;   B  = Hold duration in 60Hz VBLANKs
; =========================================================================
Screen_Transition:
    push bc
    push hl

    call Hide_All_Sprites
    Activate_amount_sprites 17

    SET_GCOL_BG_COL black
    SET_TXT_BG_COL black
    SET_TXT_COL bright_yellow
    CLG

    pop  hl
    pop  bc
    push bc

    ld   a, 31
    rst.lil $10
    ld   a, c
    rst.lil $10
    ld   a, 14
    rst.lil $10

    call print_string

    pop  bc
    call Delay_Frames_Timer

    ; Resync VBLANK tick so MainGameLoop resumes without catch-up jump
    push ix
    ld   a, $08
    rst.lil $08
    ld   a, (ix + 0)
    ld   (last_vblank_tick), a
    pop  ix
    ret