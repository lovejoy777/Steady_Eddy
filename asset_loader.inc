; =========================================================================
; File: asset_loader.inc
; Description: Registers RGBA2222 tile/sprite bitmaps into VDP buffers,
;              configures software sprite frame tables (IDs 0..16), and
;              loads the three-part title screen BGM into VDP audio RAM.
; =========================================================================

; -------------------------------------------------------------------------
; Load_Assets
; Master boot asset loader called once from Show_Title_Screen.
; -------------------------------------------------------------------------
Load_Assets:
    call Load_Tileset1_Tiles        ; Buffers 100..183 (16x16 world & UI tiles)
    call Load_Player_Bitmaps        ; Buffers 1..16 (16x16 Eddy frames)
    call Load_Gimp_Bitmaps          ; Buffers 30..41 (16x16 Gimp enemy frames)
    call Load_Blob_Bitmaps          ; Buffers 50..61 (16x16 Blob enemy frames)
    call Load_SinglePlatform_Bitmap ; Buffer 20 (16x16 moving platform)
    call Load_Hud_Header_Bitmap     ; Buffer 254 (64x32 STEADY EDDIE logo)

    call Setup_Sprites              ; Attach bitmap frames to sprites 0..16
    Activate_amount_sprites 17      ; Enable VDP sprite slots 0..16

    call loadTitleMusic1
    call loadTitleMusic2
    call loadTitleMusic3
    ret

; -------------------------------------------------------------------------
; Setup_Sprites
; Attaches bitmap IDs to VDP sprite slots 0..16 and hides them initially:
;   Sprite 0      : Player (bitmaps 1..16 -> frames 0..15)
;   Sprites 3..6  : Gimps  (bitmaps 30..41 -> frames 0..11)
;   Sprites 7..10 : Blobs  (bitmaps 50..61 -> frames 0..11)
;   Sprites 11..16: Moving Platforms (bitmap 20 -> frame 0)
; -------------------------------------------------------------------------
Setup_Sprites:
    ; 1. Sprite 0: Player
    Select_Sprite_8bit playerSprite
    call .clear_spr_frames
    ld   d, 1
    ld   e, 16
.shs_player_frm:
    Add_Frame_To_Sprite d
    inc  d
    dec  e
    jr   nz, .shs_player_frm
    Set_Sprite_Frame 0
    Hide_Sprite

    ; 2. Sprites 3..6: Gimps
    ld   c, GIMP_BASE_SPRITE
    ld   b, MAX_GIMPS
.shs_gimp_loop:
    push bc
    Select_Sprite_8bit c
    call .clear_spr_frames
    ld   d, 30
    ld   e, 12
.shs_gimp_frm:
    Add_Frame_To_Sprite d
    inc  d
    dec  e
    jr   nz, .shs_gimp_frm
    Set_Sprite_Frame 0
    Hide_Sprite
    pop  bc
    inc  c
    djnz .shs_gimp_loop

    ; 3. Sprites 7..10: Blobs
    ld   c, BLOB_BASE_SPRITE
    ld   b, MAX_BLOBS
.shs_blob_loop:
    push bc
    Select_Sprite_8bit c
    call .clear_spr_frames
    ld   d, 50
    ld   e, 12
.shs_blob_frm:
    Add_Frame_To_Sprite d
    inc  d
    dec  e
    jr   nz, .shs_blob_frm
    Set_Sprite_Frame 0
    Hide_Sprite
    pop  bc
    inc  c
    djnz .shs_blob_loop

    ; 4. Sprites 11..16: Moving Platforms
    ld   c, PLAT_BASE_SPRITE
    ld   b, MAX_PLATFORMS
.shs_plat_loop:
    push bc
    Select_Sprite_8bit c
    call .clear_spr_frames
    Add_Frame_To_Sprite 20
    Set_Sprite_Frame 0
    Hide_Sprite
    pop  bc
    inc  c
    djnz .shs_plat_loop
    ret

.clear_spr_frames:
    ld   a, 23
    rst.lil $10
    ld   a, 27
    rst.lil $10
    ld   a, 5                   ; Command 5: Clear frames for current sprite
    rst.lil $10
    ret

; =========================================================================
; Upload_RGBA2222_16x16
; Uploads a 256-byte 16x16 RGBA2222 image into VDP buffer $FA00 + D and
; registers it as 8-bit bitmap ID D.
; Inputs:
;   D  = 8-bit Bitmap ID (0..255 -> VDP Buffer 64000+D / $FA00+D)
;   HL = Pointer to 256 bytes of raw RGBA2222 pixel data
; =========================================================================
Upload_RGBA2222_16x16:
    push bc
    push de
    push hl

    ld   a, d
    ld   (.cmd_clear_id), a
    ld   (.cmd_write_id), a
    ld   (.cmd_sel_id), a

    ld   hl, .vdu_upload_hdr
    ld   bc, .vdu_upload_hdr_end - .vdu_upload_hdr
    rst.lil $18

    pop  hl
    push hl
    ld   bc, 256
    rst.lil $18

    ld   hl, .vdu_create_bmp
    ld   bc, .vdu_create_bmp_end - .vdu_create_bmp
    rst.lil $18

    pop  hl
    pop  de
    pop  bc
    ret

.vdu_upload_hdr:
    .db 23, 0, $A0              ; VDP Buffered Commands API
.cmd_clear_id:
    .db 0, $FA                  ; Buffer ID = $FA00 + D
    .db 2                       ; Command 2: Clear buffer

    .db 23, 0, $A0
.cmd_write_id:
    .db 0, $FA                  ; Buffer ID = $FA00 + D
    .db 0                       ; Command 0: Write block to buffer
    .dw 256                     ; Payload length = 256 bytes
.vdu_upload_hdr_end:

.vdu_create_bmp:
    .db 23, 27, $20             ; Select bitmap using 16-bit buffer ID
.cmd_sel_id:
    .db 0, $FA                  ; Buffer ID = $FA00 + D
    .db 23, 27, $21             ; Create bitmap from buffer
    .dw 16, 16                  ; Width = 16, Height = 16
    .db 1                       ; Pixel format = 1 (RGBA2222)
.vdu_create_bmp_end:

; =========================================================================
; Upload_RGBA2222_64x32
; Uploads a 2,048-byte 64x32 RGBA2222 banner into VDP buffer $FA00 + D.
; Inputs:
;   D  = 8-bit Bitmap ID (254 -> VDP Buffer $FAFE)
;   HL = Pointer to 2,048 bytes of raw RGBA2222 pixel data
; =========================================================================
Upload_RGBA2222_64x32:
    push bc
    push de
    push hl

    ld   a, d
    ld   (.cmd_clearhud_id), a
    ld   (.cmd_writehud_id), a
    ld   (.cmd_selhud_id), a

    ld   hl, .vdu_uploadhud_hdr
    ld   bc, .vdu_uploadhud_hdr_end - .vdu_uploadhud_hdr
    rst.lil $18

    pop  hl
    push hl
    ld   bc, 2048
    rst.lil $18

    ld   hl, .vdu_create_hudbmp
    ld   bc, .vdu_create_hudbmp_end - .vdu_create_hudbmp
    rst.lil $18

    pop  hl
    pop  de
    pop  bc
    ret

.vdu_uploadhud_hdr:
    .db 23, 0, $A0
.cmd_clearhud_id:
    .db 0, $FA
    .db 2

    .db 23, 0, $A0
.cmd_writehud_id:
    .db 0, $FA
    .db 0
    .dw 2048
.vdu_uploadhud_hdr_end:

.vdu_create_hudbmp:
    .db 23, 27, $20
.cmd_selhud_id:
    .db 0, $FA
    .db 23, 27, $21
    .dw 64, 32
    .db 1
.vdu_create_hudbmp_end:

; -------------------------------------------------------------------------
; Title Logo Banner Loader (Buffer 254 / $FAFE)
; -------------------------------------------------------------------------
Load_Hud_Header_Bitmap:
    ld   ix, Hud_List
    ld   d, 254
.hud_loop:
    ld   a, (ix+0)
    cp   $FF
    ret  z
    ld   hl, (ix+0)
    call Upload_RGBA2222_64x32
    inc  d
    lea  ix, ix + 3
    jr   .hud_loop

Hud_List:
    .dl H254
    .db $FF

H254: incbin "bitmaps/254.raw"

; -------------------------------------------------------------------------
; World Tileset Loader (Buffers 100..183)
; -------------------------------------------------------------------------
Load_Tileset1_Tiles:
    ld   ix, Tileset1_List
    ld   d, 100
.tile_loop:
    ld   a, (ix+0)
    cp   $FF
    ret  z
    ld   hl, (ix+0)
    call Upload_RGBA2222_16x16
    inc  d
    lea  ix, ix + 3
    jr   .tile_loop

Tileset1_List: 
    .dl T100, T101, T102, T103, T104, T105, T106, T107, T108, T109, T110, T111, T112, T113, T114, T115
    .dl T116, T117, T118, T119, T120, T121, T122, T123, T124, T125, T126, T127, T128, T129, T130, T131
    .dl T132, T133, T134, T135, T136, T137, T138, T139, T140, T141, T142, T143, T144, T145, T146, T147
    .dl T148, T149, T150, T151, T152, T153, T154, T155, T156, T157, T158, T159, T160, T161, T162, T163
    .dl T164, T165, T166, T167, T168, T169, T170, T171, T172, T173, T174, T175, T176, T177, T178, T179
    .dl T180, T181, T182, T183, T184, T185, T186, T187, T188, T189, T190, T191, T192, T193, T194, T195
    .dl T196, T197, T198, T199, T200, T201
    .db $FF

; World 1 (Overworld) & Shared Tiles
T100: incbin "bitmaps/100.raw"  ; Sky (blank)
T101: incbin "bitmaps/101.raw"  ; Grass floor
T102: incbin "bitmaps/102.raw"  ; Wall variant 1
T103: incbin "bitmaps/103.raw"  ; Wall---------------------------------------
T104: incbin "bitmaps/104.raw"  ; Bedrock
T105: incbin "bitmaps/105.raw"  ; Mystery box (?)
T106: incbin "bitmaps/106.raw"  ; Exclamation box (!)
T107: incbin "bitmaps/107.raw"  ; Tree top
T108: incbin "bitmaps/108.raw"  ; Tree trunk mid
T109: incbin "bitmaps/109.raw"  ; Tree trunk base
T110: incbin "bitmaps/110.raw"  ; Bush large
T111: incbin "bitmaps/111.raw"  ; Bush medium
T112: incbin "bitmaps/112.raw"  ; Bush small
T113: incbin "bitmaps/113.raw"  ; Bush with flowers
T114: incbin "bitmaps/114.raw"  ; Bridge left
T115: incbin "bitmaps/115.raw"  ; Bridge mid
T116: incbin "bitmaps/116.raw"  ; Bridge right
T117: incbin "bitmaps/117.raw"  ; Crate
T118: incbin "bitmaps/118.raw"  ; Ladder mid
T119: incbin "bitmaps/119.raw"  ; Ladder base-----------------------------
T120: incbin "bitmaps/120.raw"  ; Ladder top
T121: incbin "bitmaps/121.raw"  ; Single platform
T122: incbin "bitmaps/122.raw"  ; Platform left end-----------------------
T123: incbin "bitmaps/123.raw"  ; Platform right end----------------------
T124: incbin "bitmaps/124.raw"  ; White block
T125: incbin "bitmaps/125.raw"  ; Cloud
T126: incbin "bitmaps/126.raw"  ; Water hazard
T127: incbin "bitmaps/127.raw"  ; Signpost
T128: incbin "bitmaps/128.raw"  ; Green bottle
T129: incbin "bitmaps/129.raw"  ; Yellow bottle
T130: incbin "bitmaps/130.raw"  ; Blue bottle
T131: incbin "bitmaps/131.raw"  ; Purple bottle
T132: incbin "bitmaps/132.raw"  ; Coin frame 0
T133: incbin "bitmaps/133.raw"  ; Coin frame 1
T134: incbin "bitmaps/134.raw"  ; Coin frame 2
T135: incbin "bitmaps/135.raw"  ; Coin frame 3
T136: incbin "bitmaps/136.raw"  ; Coin frame 4
T137: incbin "bitmaps/137.raw"  ; Coin frame 5
T138: incbin "bitmaps/138.raw"  ; Coin frame 6
T139: incbin "bitmaps/139.raw"  ; Coin frame 7
T140: incbin "bitmaps/140.raw"  ; Coin frame 8
T141: incbin "bitmaps/141.raw"  ; Coin frame 9
T142: incbin "bitmaps/142.raw"  ; Coin frame 10
T143: incbin "bitmaps/143.raw"  ; Coin frame 11
T144: incbin "bitmaps/144.raw"  ; Portal frame 1
T145: incbin "bitmaps/145.raw"  ; Eddy static icon (HUD/Title)
T146: incbin "bitmaps/146.raw"  ; Gimp static icon (Title/Game Over)
T147: incbin "bitmaps/147.raw"  ; Black tile
T148: incbin "bitmaps/148.raw"  ; Portal staticimage

; Fruit Collectibles
T149: incbin "bitmaps/149.raw"  ; Apple green
T150: incbin "bitmaps/150.raw"  ; Pear green
T151: incbin "bitmaps/151.raw"  ; Grapes green
T152: incbin "bitmaps/152.raw"  ; Apple orange
T153: incbin "bitmaps/153.raw"  ; Pear orange
T154: incbin "bitmaps/154.raw"  ; Grapes orange
T155: incbin "bitmaps/155.raw"  ; Apple pink
T156: incbin "bitmaps/156.raw"  ; Pear pink
T157: incbin "bitmaps/157.raw"  ; Grapes purple
T158: incbin "bitmaps/158.raw"  ; Apple red
T159: incbin "bitmaps/159.raw"  ; Pear red
T160: incbin "bitmaps/160.raw"  ; Grapes red
T161: incbin "bitmaps/161.raw"  ; Portal warp tile 1st frame
T162: incbin "bitmaps/162.raw"  ; Deep water

; World 2 (The Cave) Tiles
T163: incbin "bitmaps/163.raw"  ; Cave grey air/background tile
T164: incbin "bitmaps/164.raw"  ; Ice floor----------------------------------
T165: incbin "bitmaps/165.raw"  ; Solid ice block---------------------------
T166: incbin "bitmaps/166.raw"  ; Cave wall 1
T167: incbin "bitmaps/167.raw"  ; Cave bedrock
T168: incbin "bitmaps/168.raw"  ; Snow/glow ice floor--------------------------------
T169: incbin "bitmaps/169.raw"  ; Cave wall 2
T170: incbin "bitmaps/170.raw"  ; Cave box (?)
T171: incbin "bitmaps/171.raw"  ; Cave box (!)
T172: incbin "bitmaps/172.raw"  ; Red big shroom (decor)
T173: incbin "bitmaps/173.raw"  ; Red small shroom (decor)
T174: incbin "bitmaps/174.raw"  ; Yellow big shroom (decor)
T175: incbin "bitmaps/175.raw"  ; Yellow small shroom (decor)
T176: incbin "bitmaps/176.raw"  ; Purple big shroom (decor)
T177: incbin "bitmaps/177.raw"  ; Purple small shroom (decor)
T178: incbin "bitmaps/178.raw"  ; Green big shroom (decor)
T179: incbin "bitmaps/179.raw"  ; Green small shroom (decor)
T180: incbin "bitmaps/180.raw"  ; Lava core (hazard)
T181: incbin "bitmaps/181.raw"  ; Lava big (hazard)
T182: incbin "bitmaps/182.raw"  ; Lava small (hazard)
T183: incbin "bitmaps/183.raw"  ; Cave single platform

T184: incbin "bitmaps/184.raw"  ; Portal tile 2nd frame
T185: incbin "bitmaps/185.raw"  ; Bunty Interact Tile
T186: incbin "bitmaps/186.raw"  ; Miner Interact Tile

; UI Tiles (Buffers 190 - 202)
T187: incbin "bitmaps/187.raw"  ; Up arrow Key
T188: incbin "bitmaps/188.raw"  ; Down arrow Key
T189: incbin "bitmaps/189.raw"  ; Left arrow Key
T190: incbin "bitmaps/190.raw"  ; Right arrow Key
T191: incbin "bitmaps/191.raw"  ; Lefthand space Key
T192: incbin "bitmaps/192.raw"  ; Righthand space Key
T193: incbin "bitmaps/193.raw"  ; 1 Key
T194: incbin "bitmaps/194.raw"  ; 2 Key
T195: incbin "bitmaps/195.raw"  ; C Key
T196: incbin "bitmaps/196.raw"  ; I Key
T197: incbin "bitmaps/197.raw"  ; M Key
T198: incbin "bitmaps/198.raw"  ; P Key
T199: incbin "bitmaps/199.raw"  ; S Key
T200: incbin "bitmaps/200.raw"  ; Menu Selector Cursor
T201: incbin "bitmaps/201.raw"  ; skywall, used above walls in the sky to combat cheat jumping

; -------------------------------------------------------------------------
; Player Sprite Bitmaps (Buffers 1..16)
; -------------------------------------------------------------------------
Load_Player_Bitmaps:
    ld   ix, Player_List
    ld   d, 1
.p_loop:
    ld   a, (ix+0)
    cp   $FF
    ret  z
    ld   hl, (ix+0)
    call Upload_RGBA2222_16x16
    inc  d
    lea  ix, ix + 3
    jr   .p_loop

Player_List: 
    .dl S001, S002, S003, S004, S005, S006, S007, S008, S009, S010, S011, S012, S013, S014, S015, S016
    .db $FF

S001: incbin "spriteBMs/001.raw"
S002: incbin "spriteBMs/002.raw"
S003: incbin "spriteBMs/003.raw"
S004: incbin "spriteBMs/004.raw"
S005: incbin "spriteBMs/005.raw"
S006: incbin "spriteBMs/006.raw"
S007: incbin "spriteBMs/007.raw" 
S008: incbin "spriteBMs/008.raw"
S009: incbin "spriteBMs/009.raw"
S010: incbin "spriteBMs/010.raw"
S011: incbin "spriteBMs/011.raw"
S012: incbin "spriteBMs/012.raw"
S013: incbin "spriteBMs/013.raw"
S014: incbin "spriteBMs/014.raw"
S015: incbin "spriteBMs/015.raw"
S016: incbin "spriteBMs/016.raw"

; -------------------------------------------------------------------------
; Gimp Enemy Bitmaps (Buffers 30..41)
; -------------------------------------------------------------------------
Load_Gimp_Bitmaps:
    ld   ix, Gimp_List
    ld   d, 30
.g_loop:
    ld   a, (ix+0)
    cp   $FF
    ret  z
    ld   hl, (ix+0)
    call Upload_RGBA2222_16x16
    inc  d
    lea  ix, ix + 3
    jr   .g_loop

Gimp_List: 
    .dl S030, S031, S032, S033, S034, S035, S036, S037, S038, S039, S040, S041
    .db $FF

S030: incbin "spriteBMs/030.raw"  ; Down 0
S031: incbin "spriteBMs/031.raw"  ; Down 1
S032: incbin "spriteBMs/032.raw"  ; Down 2
S033: incbin "spriteBMs/033.raw"  ; Left 0
S034: incbin "spriteBMs/034.raw"  ; Left 1
S035: incbin "spriteBMs/035.raw"  ; Left 2
S036: incbin "spriteBMs/036.raw"  ; Right 0
S037: incbin "spriteBMs/037.raw"  ; Right 1
S038: incbin "spriteBMs/038.raw"  ; Right 2
S039: incbin "spriteBMs/039.raw"  ; Up 0
S040: incbin "spriteBMs/040.raw"  ; Up 1
S041: incbin "spriteBMs/041.raw"  ; Up 2

; -------------------------------------------------------------------------
; Blob Enemy Bitmaps (Buffers 50..61)
; -------------------------------------------------------------------------
Load_Blob_Bitmaps:
    ld   ix, Blob_List
    ld   d, 50
.b_loop:
    ld   a, (ix+0)
    cp   $FF
    ret  z
    ld   hl, (ix+0)
    call Upload_RGBA2222_16x16
    inc  d
    lea  ix, ix + 3
    jr   .b_loop

Blob_List: 
    .dl S050, S051, S052, S053, S054, S055, S056, S057, S058, S059, S060, S061
    .db $FF

S050: incbin "spriteBMs/050.raw"  ; Idle 0
S051: incbin "spriteBMs/051.raw"  ; Idle 1
S052: incbin "spriteBMs/052.raw"  ; Idle 2
S053: incbin "spriteBMs/053.raw"  ; Patrol 0
S054: incbin "spriteBMs/054.raw"  ; Patrol 1
S055: incbin "spriteBMs/055.raw"  ; Patrol 2
S056: incbin "spriteBMs/056.raw"  ; Patrol 3
S057: incbin "spriteBMs/057.raw"  ; Patrol 4
S058: incbin "spriteBMs/058.raw"  ; Patrol 5
S059: incbin "spriteBMs/059.raw"  ; Patrol 6
S060: incbin "spriteBMs/060.raw"  ; Patrol 7
S061: incbin "spriteBMs/061.raw"  ; Angry/Hit frame

; -------------------------------------------------------------------------
; Moving Platform Bitmap (Buffer 20)
; -------------------------------------------------------------------------
Load_SinglePlatform_Bitmap:
    ld   d, 20
    ld   hl, P020
    call Upload_RGBA2222_16x16
    ret

P020: incbin "spriteBMs/020.raw"

; =========================================================================
; Title / Game Over Background Music Loader
; Uploads the 3 raw PCM chunks (25,654 + 31,335 + 26,897 = 83,886 bytes)
; into VDP buffers 64200..64202, consolidates them into buffer 64200,
; and registers Sample -5 as one continuous 5,243 ms PCM track!
; =========================================================================



; =========================================================================
; Title / Game Over Background Music PCM Samples (VDP Sample IDs -5..-7)
; =========================================================================
loadTitleMusic1:
    ld   hl, bgmPart1Str
    ld   bc, endBgmPart1Str - bgmPart1Str
    rst.lil $18
    ret
bgmPart1Str:
    .db  23, 0, $85                 ; VDP Audio API
    .db  -5, 5                      ; Sample ID -5, Command 5 (Sample Mgmt)
    .db  0                          ; Sub-command 0: Load Sample
    .dl  25654                      ; Byte length
    incbin "sounds/TitleTrack1.raw"
endBgmPart1Str:

loadTitleMusic2:
    ld   hl, bgmPart2Str
    ld   bc, endBgmPart2Str - bgmPart2Str
    rst.lil $18
    ret
bgmPart2Str:
    .db  23, 0, $85
    .db  -6, 5
    .db  0
    .dl  31335
    incbin "sounds/TitleTrack2.raw"
endBgmPart2Str:

loadTitleMusic3:
    ld   hl, bgmPart3Str
    ld   bc, endBgmPart3Str - bgmPart3Str
    rst.lil $18
    ret
bgmPart3Str:
    .db  23, 0, $85
    .db  -7, 5
    .db  0
    .dl  26897
    incbin "sounds/TitleTrack3.raw"
endBgmPart3Str:
