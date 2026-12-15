; =========================================================================
; File: retained.inc
; Description: Retained-mode horizontal viewport scrolling (VDU 23, 7, 2),
;              exposed edge column seeding, single-tile redraw queue, and
;              in-place animated coin frame replacement.
; =========================================================================

; Retained terrain. All pixel coordinates use mode 8 unscaled graphics.
; Limit incremental displacement to 16: the entering strip touches at most
; two tile columns. Larger discontinuities seed the field from the live map.
Render_Retained:
    ld a,(map_dirty)
    or a
    jp nz,Retained_Seed
    ld iy,ram_buffer
    xor a
    ld (last_selected_tile),a
    ld hl,(CamX_Pixels)
    ld de,(Last_CamX_Pixels)
    or a
    sbc hl,de
    jp z,Retained_Changes
    ld a,1                      ; camera advancing -> scroll left
    jp p,.positive
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
    xor a                       ; camera reversing -> scroll right
.positive:
    ld (rs_dir),a
    ld de,17
    or a
    sbc hl,de
    jp nc,Retained_Seed
    add hl,de
    ld a,l
    ld (rs_width),a
    ld a,(current_sky_col)
    add a,128
    ld (rs_scroll_bg),a
    ld hl,rs_packet
    ld bc,rs_end-rs_packet
    rst.lil $18
    ld a,(CamX_SubTile)
    ld c,a
    ld a,(rs_dir)
    or a
    jr z,.left_edge
    ; First/last exposed screen x: 320-width .. 319
    ld hl,320
    ld de,0
    ld a,(rs_width)
    ld e,a
    or a
    sbc hl,de
    call Retained_Column_Index
    ld (rs_first),a
    ld hl,319
    jr .bounds
.left_edge:
    xor a
    ld (rs_first),a
    ld hl,0
    ld a,(rs_width)
    dec a
    ld l,a
.bounds:
    call Retained_Column_Index
    ld (rs_last),a
    ld a,(rs_first)
.columns:
    ld d,a
    ld b,1
.rows:
    call Retained_Read
    or a
    jr z,.next
    ld hl,current_sky_tile
    cp (hl)
    call nz,Buffer_Tile_At_Grid_Pos
.next:
    inc b
    ld a,b
    cp MAP_HEIGHT
    jr c,.rows
    ld a,(rs_last)
    cp d
    jr z,Retained_Changes
    ld a,d
    inc a
    jr .columns

; HL = screen pixel, C = camera subtile; return relative tile column.
Retained_Column_Index:
    ld de,0
    ld e,c
    add hl,de
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    ld a,l
    ret

Retained_Seed:
    xor a
    ld (map_dirty),a
    ld (rs_dirty),a
    inc a
    ld (hud_dirty),a
    jp Render_Visible_Window

; B=row, D=relative column. Uses only AF/HL/DE; preserves DE.
Retained_Read:
    push de
    ld hl,0
    ld l,b
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld a,(CamX_Tile)
    add a,d
    ld de,0
    ld e,a
    add hl,de
    ld de,Active_MapData
    add hl,de
    ld a,(hl)
    pop de
    ret

Retained_Changes:
    ld a,(CamX_SubTile)
    or a
    ld a,20
    jr z,.limit
    inc a
.limit:
    ld c,a
    ld a,(rs_dirty)
    ld hl,Tile_Redraw_Queue
.dirty:
    or a
    jr z,.coins
    push af
    ld d,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld a,(CamX_Tile)
    ld e,a
    ld a,d
    sub e
    cp c
    jr nc,.skip
    ld d,a
    call Retained_Read
    call Retained_Replace
.skip:
    pop hl
    pop af
    dec a
    jr .dirty
.coins:
    ld (rs_dirty),a
    ld a,(coin_anim_ticked)
    or a
    jp z,Retained_Flush
    call Retained_Flush
    ; Scan once per animation tick; traverse adjacent map cells by pointer.
    ld b,1
.row:
    ld d,0
    call Retained_Read          ; HL points at first cell
.col:
    ld a,(hl)
    cp coinTile
    jr nz,.advance
    push hl
    call Retained_Replace
    pop hl
.advance:
    inc hl
    inc d
    ld a,d
    cp c
    jr c,.col
    ; Bound output even on hypothetical all-coin maps.
    push bc
    call Retained_Flush
    pop bc
    inc b
    ld a,b
    cp MAP_HEIGHT
    jr c,.row
    ret

; Replace a visible tile including pixels that become transparent. Plot a
; sky-coloured filled rectangle at its position, then the new bitmap.
Retained_Replace:
    push af
    push de
    ld hl,0
    ld l,d
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,0
    ld a,(CamX_SubTile)
    ld e,a
    or a
    sbc hl,de
    ld (iy+0),18
    ld (iy+1),0
    ld a, (current_sky_col)
    ld (iy+2),a
    ld (iy+3),25
    ld (iy+4),4                ; absolute move
    ld (iy+5),l
    ld (iy+6),h
    ld de,15
    add hl,de
    ld (iy+9),25
    ld (iy+10),101             ; absolute filled rectangle
    ld (iy+11),l
    ld (iy+12),h
    ld a,b
    rlca
    rlca
    rlca
    rlca
    ld (iy+7),a
    ld (iy+8),0
    add a,15
    ld (iy+13),a
    ld (iy+14),0
    lea iy,iy+15
    pop de
    pop af
    or a
    ret z
    ld hl,current_sky_tile
    cp (hl)
    ret z
    jp Buffer_Tile_At_Grid_Pos

Retained_Flush:
    lea hl,iy+0
    ld de,ram_buffer
    or a
    sbc hl,de
    ret z
    push bc
    push hl
    pop bc
    ld hl,ram_buffer
    rst.lil $18
    pop bc
    ld iy,ram_buffer
    ret

; Callers provide C=world column and E=row. Overflow requests a full seed.
Queue_Tile_Redraw:
    push af
    push hl
    push de
    ld a,e
    or a
    jr z,.done
    cp MAP_HEIGHT
    jr nc,.done
    ld a,(rs_dirty)
    cp TILE_QUEUE_SIZE
    jr nc,.overflow
    ld hl,0
    ld l,a
    inc a
    ld (rs_dirty),a
    add hl,hl
    ld a,e
    ld de,Tile_Redraw_Queue
    add hl,de
    ld (hl),c
    inc hl
    ld (hl),a
    jr .done
.overflow:
    ld a,1
    ld (map_dirty),a
.done:
    pop de
    pop hl
    pop af
    ret

rs_dirty: db 0
rs_first: db 0
rs_last: db 0
rs_packet:
    db 24,0,0,239,0,63,1,16,0
    db 17
rs_scroll_bg:
    db 128+sky_blue            ; Patched dynamically with 128 + current_sky_col
    db 23,7,2
rs_dir: db 1
rs_width: db 1
    db 17,128+black,26
rs_end:
