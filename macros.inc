; =========================================================================
; File: macros.inc
; Description: Core Agon MOS API and VDP Mode 8 graphics, text, audio,
;              and software sprite VDU command macros.
; =========================================================================

; Call a MOS API function (e.g. MOSCALL $08 = sysvars, $1E = key matrix)
macro MOSCALL arg1
    ld   a, arg1
    rst.lil $08
endmacro

; Silence and reset a VDP audio channel
macro RESET_CHANNEL channel
    ld   a, 23
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, $85
    rst.lil $10
    ld   a, channel
    rst.lil $10
    ld   a, 10
    rst.lil $10
endmacro

; Wait for next Vertical Blanking Interval (VBLANK)
macro V_SYNC
    ld   a, 23
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, $C3
    rst.lil $10
endmacro

; Clear text screen (VDU 12) - Note: resets VDP sprite count; use CLG in-game
macro CLS
    ld   a, 12
    rst.lil $10
endmacro

; Clear graphics viewport to current graphics background color (VDU 16)
macro CLG
    ld   a, 16
    rst.lil $10
endmacro

; Set VDP screen mode (Mode 8 = 320x240, 64 colors, single-buffered)
macro SET_MODE mode
    ld   a, 22
    rst.lil $10
    ld   a, mode
    rst.lil $10
endmacro

; Set text foreground color (0..63)
macro SET_TXT_COL col
    ld   a, 17
    rst.lil $10
    ld   a, col
    rst.lil $10
endmacro

; Set text background color (0..63 -> sent as 128 + col)
macro SET_TXT_BG_COL col
    ld   a, 17
    rst.lil $10
    ld   a, col
    add  a, 128
    rst.lil $10
endmacro

; Set graphics foreground color (GCOL 0, col)
macro SET_GCOL_COL col
    ld   a, 18
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, col
    rst.lil $10
endmacro

; Set graphics background color (GCOL 0, 128 + col)
macro SET_GCOL_BG_COL col
    ld   a, 18
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, col
    add  a, 128
    rst.lil $10
endmacro

; Switch VDP to native pixel coordinates instead of 1280x1024 BBC BASIC units
macro SET_NONSCALED_GRAPHICS
    ld   a, 23
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, 192
    rst.lil $10
    ld   a, 0
    rst.lil $10
endmacro

; Hide blinking text cursor
macro HIDE_CURSOR
    ld   a, 23
    rst.lil $10
    ld   a, 1
    rst.lil $10
    ld   a, 0
    rst.lil $10
endmacro

; Show blinking text cursor
macro SHOW_CURSOR
    ld   a, 23
    rst.lil $10
    ld   a, 1
    rst.lil $10
    ld   a, 1
    rst.lil $10
endmacro

; Move text cursor to character column X (0..39), row Y (0..29)
macro TABTO x, y
    ld   a, 31
    rst.lil $10
    ld   a, x
    rst.lil $10
    ld   a, y
    rst.lil $10
endmacro

; Clear all VDP buffered bitmaps/samples
macro CLEAR_ALL_BUFFERS
    ld   a, 23
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, $A0
    rst.lil $10
    ld   a, $FF
    rst.lil $10
    ld   a, $FF
    rst.lil $10
    ld   a, 2
    rst.lil $10
endmacro

; Draw a filled solid rectangle from (x1, y1) to (x2, y2) in color bgcol
macro Draw_Filled_Rect x1, y1, x2, y2, bgcol
    SET_GCOL_COL bgcol

    ld   a, 25
    rst.lil $10
    ld   a, 69                  ; PLOT 69: Move absolute
    rst.lil $10

    ld   hl, x1
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10

    ld   hl, y1
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10

    ld   a, 25
    rst.lil $10
    ld   a, 101                 ; PLOT 101: Filled rectangle absolute
    rst.lil $10

    ld   hl, x2
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10

    ld   hl, y2
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10

    SET_GCOL_COL black
endmacro

; Select active 8-bit bitmap ID (0..255) for subsequent Draw_Tile calls
macro Select_Buffer_8bit bid
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 0
    rst.lil $10
    ld   a, bid
    rst.lil $10
endmacro

; Draw currently selected bitmap at screen pixel coordinates (tile_x, tile_y)
macro Draw_Tile tile_x, tile_y
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 3
    rst.lil $10
    ld   hl, tile_x
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10
    ld   hl, tile_y
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10
endmacro

; Select active VDP sprite slot (0..16)
macro Select_Sprite_8bit sid
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 4
    rst.lil $10
    ld   a, sid
    rst.lil $10
endmacro

; Append 8-bit bitmap ID to currently selected sprite's frame table
macro Add_Frame_To_Sprite bid
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 6
    rst.lil $10
    ld   a, bid
    rst.lil $10
endmacro

; Activate sprite slots 0..(amount - 1)
macro Activate_amount_sprites amount
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 7
    rst.lil $10
    ld   a, amount
    rst.lil $10
endmacro

; Select 0-based animation frame on currently selected sprite
macro Set_Sprite_Frame frame
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 10
    rst.lil $10
    ld   a, frame
    rst.lil $10
endmacro

; Make currently selected sprite visible
macro Show_Sprite
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 11
    rst.lil $10
endmacro

; Hide currently selected sprite
macro Hide_Sprite
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 12
    rst.lil $10
endmacro

; Move currently selected sprite to screen pixel coordinates (x_addr, y_addr)
macro Move_Sprite_To x_addr, y_addr
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 13
    rst.lil $10

    ld   hl, x_addr
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10

    ld   hl, y_addr
    ld   a, l
    rst.lil $10
    ld   a, h
    rst.lil $10
endmacro

; Commit all pending software sprite visibility, frame, and position updates
macro Update_GPU
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 15
    rst.lil $10
endmacro