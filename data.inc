; =========================================================================
; File: data.inc
; Description: Per-world spawn tables and waypoint paths for moving
;              platforms, Gimp patrols, Blob sentries, and Bottle Portals.
; =========================================================================

;===============================================================================
; Format per Moving Platform:
;   db active (1), axis (0=X, 1=Y), dir (0=Up,1=Down,2=Right,3=Left), speed (1)
;   dw min_bound, max_bound     (16-bit World X or Y bounds!)
;   dw start_world_x, start_world_y
; Terminated with db $FF
;===============================================================================

;---------------------
; World 1 Platforms
;---------------------
world_01_platforms:
    ; Platform 1:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 0, 2, 1
    ; min_bound, max_bound
    dw 128, 224
    ; start_world_x, start_world_y
    dw 128, 144

    ; Platform 2:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 1, 0, 1
    ; min_bound, max_bound
    dw 64, 200
    ; start_world_x, start_world_y
    dw 704, 160

    ; Platform 3:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 0, 2, 1
    ; min_bound, max_bound
    dw 1312, 1392
    ; start_world_x, start_world_y
    dw 1344, 192

    ; Platform 4:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 0, 2, 1
    ; min_bound, max_bound
    dw 1840, 1968
    ; start_world_x, start_world_y
    dw 1888, 112

    db $FF

;---------------------
; World 2 Platforms
;---------------------
world_02_platforms:
    ; Platform 1:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 0, 2, 1
    ; min_bound, max_bound
    dw 496, 624
    ; start_world_x, start_world_y
    dw 576, 208

    ; Platform 2:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 1, 0, 1
    ; min_bound, max_bound
    dw 96, 184
    ; start_world_x, start_world_y
    dw 640, 144

    ; Platform 3:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 0, 2, 1
    ; min_bound, max_bound
    dw 1216, 1408
    ; start_world_x, start_world_y
    dw 1344, 144

    ; Platform 4:
    ; active, axis, dir (0=Up,1=Down,2=Right,3=Left), speed (1)
    db 1, 1, 0, 1
    ; min_bound, max_bound
    dw 48, 200
    ; start_world_x, start_world_y
    dw 1568, 128

    db $FF


;=====================================================
; Gimp Waypoint Tables per World
; Format: dw Target_X, Target_Y
; Terminated with dw $FFFF
;----------------------------------------------------
; Format per Gimp:
;   db active (1)
;   dw start_world_x, start_world_y
;   dl path_table_ptr
; Terminated with db $FF
;======================================================

;---------------------
; World 1 Gimps
;---------------------
world_01_gimps:
    db 1
    dw 160, 64
    dl world_01_gimp1_path

    db 1
    dw 500, 192
    dl world_01_gimp2_path

    db 1
    dw 1552, 192
    dl world_01_gimp3_path

    db $FF                  ; End of Gimp spawns for World 0

;---------------------
; World 2 Gimps
;---------------------
world_02_gimps:
    db 1
    dw 96, 192
    dl world_02_gimp1_path
 
    db 1
    dw 320, 112
    dl world_02_gimp2_path

    db 1
    dw 1456, 32
    dl world_02_gimp3_path

    db $FF                  ; End of Gimp spawns for World 1

;---------------------
; World 1 Gimp Paths
;---------------------
world_01_gimp1_path:
    dw 192, 64
    dw 48, 64
    dw 160, 64; loop back
    dw $FFFF
world_01_gimp2_path:
    dw 1072, 112
    dw 1072, 48
    dw 1200, 48
    dw 1200, 192
    dw 1072, 192
    dw 1072, 112
    dw 1200, 112
    dw 1200, 48
    dw 1072, 192
    dw 1200, 192
    dw 1200, 112
    dw 1152, 112
    dw $FFFF
world_01_gimp3_path:
    dw 1744, 192
    dw 1408, 192
    dw 1552, 192
    dw $FFFF

;---------------------
; world 2 Gimps Paths
;---------------------
world_02_gimp1_path:
    dw 64, 192
    dw 176, 192
    dw 176, 144
    dw 96, 144
    dw 96, 96
    dw 192, 96
    dw 192, 48
    dw 64, 48
    dw 192, 48
    dw 192, 96
    dw 96, 96
    dw 96, 144
    dw 176, 144
    dw 176, 192
    dw 96, 192
    dw $FFFF
world_02_gimp2_path:
    dw 400, 112
    dw 400, 64
    dw 256, 64
    dw 400, 64
    dw 400, 112
    dw 272, 112
    dw 272, 160
    dw 224, 160
    dw 272, 160
    dw 272, 112
    dw 320, 112
    dw $FFFF
world_02_gimp3_path:
    dw 1440, 32
    dw 1440, 96
    dw 1424, 96
    dw 1520, 96
    dw 1520, 112
    dw 1552, 112
    dw 1520, 112
    dw 1520, 96
    dw 1424, 96
    dw 1440, 96
    dw 1440, 32
    dw 1456, 32
    dw $FFFF

;=============================================================
; Format per Blob:
;   db active (1)
;   dw spawn_world_x, spawn_world_y
;   dl path_table_ptr
; Terminated with db $FF
;============================================================

world_01_blobs:
    db 1
    dw 336, 176
    dl world_01_blob1_path
    db 1
    dw 1040, 192
    dl world_01_blob2_path
    db 1
    dw 1360, 48
    dl world_01_blob3_path
    db $FF
world_01_blob1_path:
    dw 276, 176
    dw 432, 176
    dw $FFFF
world_01_blob2_path:
    dw 1024, 192
    dw 1120, 192
    dw $FFFF
world_01_blob3_path:
    dw 1232, 48
    dw 1472, 48
    dw $FFFF

; World 02
world_02_blobs:
    db $FF

; ===================================================================
; World Bottle -> Door Portal Tables
; Format per entry (9 bytes):
;   db bottle_tile_id   (128=Green, 129=Yellow, 130=Blue, 131=Purple)
;   db door_col         (0..127 tile column where door 148 spawns)
;   db door_row         (0..14 tile row where door 148 spawns)
;   dw dest_world_x     (Target World X in pixels, 0..2032)
;   dw dest_world_y     (Target World Y in pixels, 0..224)
;   db door_active      (RAM state: 0 = hidden/locked, 1 = spawned/open)
;   db reserved         (Padding / future use)
; Terminated with db $FF
; ===================================================================
World_Portal_Table:
    .dl world_01_portals
    .dl world_02_portals

world_01_portals:
    ; Green Bottle (128) -> Spawns Door at Col 10, Row 12 -> Teleports to X=480, Y=176
    db greenBottleTile, 34, 8
    dw 752, 96
    db 0, 0

    ; Yellow Bottle (129) -> Spawns Door at Col 35, Row 12 -> Teleports to X=960, Y=176
    db yellowBottleTile, 0, 2
    dw 304, 48
    db 0, 0

    ; Blue Bottle (130) -> Spawns Door at Col 65, Row 12 -> Teleports to X=1440, Y=176
    db blueBottleTile, 74, 7
    dw 1232, 112
    db 0, 0

    ; Purple Bottle (131) -> Spawns Door at Col 95, Row 12 -> Teleports to X=1840, Y=176
    db purpleBottleTile, 90, 9 ;127, 5
    dw 2032, 80
    db 0, 0

    db $FF

world_02_portals:
    ; Green Bottle (128) -> Spawns Door (TRAP)
    db greenBottleTile, 64, 2
    dw 16, 192
    db 0, 0

    ; Yellow Bottle (129) -> Spawns Door
    db yellowBottleTile, 120, 11
    dw 2000, 192
    db 0, 0

    ; Blue Bottle (130) -> Spawns Door
    db blueBottleTile, 14, 7
    dw 464, 64
    db 0, 0

    ; Purple Bottle (131) -> Spawns Door
    db purpleBottleTile, 73, 9 ;127, 5
    dw 1648, 80
    db 0, 0

    db $FF
