 ; ********************************************
 ; * Written by Steve Lovejoy 2026
 ; * For the Agon Light 2 & Agon Console8
 ; ********************************************
 
    .include "macros.inc"
    
    .assume adl=1                       ; ez80 ADL memory mode
    .org $40000                         ; load code here

    jp start_here                       ; jump to start of code

    .align 64                           ; MOS header
    .db "MOS",0,1     

;----------
; Includes
;----------
    .include "main.asm"
    .include "mainSubs.inc"
    .include "data.inc"
    .include "asset_loader.inc"
    .include "playSounds.inc"
    .include "screens.inc"
    .include "input.inc"
    .include "playerMovement.inc"
    .include "playerCollision.inc"
    .include "extraLife.inc"
    .include "gimpMovement.inc"
    .include "blobMovement.inc"
    .include "drawHud.inc"
    .include "worldMaps.inc"
    .include "scrolling_map.inc"
    .include "retained.inc"
    .include "collectables.inc"
    .include "platformMovement.inc"
    .include "portals.inc"
    .include "signs.inc"
    .include "strings.inc"
    .include "gameOver.inc"
    
; --------------------
; COLOUR CONSTANTS
; --------------------
black:            equ     0
red:              equ     1
green:            equ     2
yellow:           equ     3
blue:             equ     4
magenta:          equ     5
cyan:             equ     6
grey:             equ     30
gray:             equ     29
dark_grey:        equ     8
bright_red:       equ     9
bright_green:     equ     10
bright_yellow:    equ     11
bright_blue:      equ     12
bright_magenta:   equ     13
bright_cyan:      equ     14
bright_white:     equ     15
sky_blue:         equ     22

;------------------------------------------------------------------
; screen size in mode 8 320x240 pixels, 64 colours, double buffer
; (128x15 tiles)
;------------------------------------------------------------------
; Game Vars
;------------------
;--------
; Timers
;--------
; delay counter for death
delay_frames:           equ   120
transition_duration:    equ   90       ; Transition screen hold (60 = 1s, 120 = 2s)
; Background Music
bgm_current_part:       db    0                  ; 0 = Playing Part 1, 1 = Playing Part 2
bgm_timer:              dl    1                  ; Frame counter for switching buffers for 1st run
;---------
; General
;---------
starting_world:         db    0
cheat_world_active:     db    0         ; 0 = Hidden, 1 = Show W1/W2 badge in bottom-right
current_world_ptr:      dl    World_01_MapData           ; default world from data block in data.inc
current_world_id:       db    0
MAX_WORLDS:             equ   1
game_screen_offset_x:   dl    0  
game_screen_offset_y:   dl    0
;------------
; Debug Vars 
;------------ 
isMusicActive:          equ   1
music_is_active:        db    0
isDebugActive:          equ   0    
debug_is_active:        db    0        ; set 0 for off and 1 for on
debug_delay_counter:    db    60       ; delay counter for debugging
;----------
; HUD Vars 
;----------
hud_is_active:          db    0        ; 0 = Inactive (Default)
hud_delay_counter:      db    1        ; delay counter for debugging

;-------------
; sprite ID's
;-------------
playerSprite:           equ   0
sPlatformSprite:        equ   1
bulletSprite:           equ   2

; Map
MAP_WIDTH:       equ 128
MAP_HEIGHT:      equ 15
VIEW_COLS:       equ 21
tileX:           dl  0
tileY:           dl  0
; Camera
MAX_CAM_X:       equ 1728      ; (128 - 22) * 16
CamX_Pixels:     dl  0         ; 24-bit total camera X pixel position (0..1712)
CamX_Tile:       db  0         ; Tile index offset in map array = CamX_Pixels / 16
CamX_SubTile:    db  0         ; Fine pixel offset within tile = CamX_Pixels % 16

DEADZONE_LEFT:   EQU 120       ; Left threshold before camera scrolls left
DEADZONE_RIGHT:  EQU 180       ; Right threshold before camera scrolls right
MAX_WORLD_X:     EQU 2032      ; (128 map cols * 16px) - 16px player width

Player_WorldX:   dl  0        ; 32 Start world X position (in pixels)
Player_WorldY:   dl  0       ; Start world Y position (row 12, above ground)
Player_ScreenX:  dl  0        ; 32 Render X coordinate on screen
Player_ScreenY:  dl  0       ; Render Y coordinate on screen

Eddy_Vx:         db  0         ; Horizontal velocity (-2, 0, 2)
Eddy_Vy:         db  0         ; Vertical velocity (gravity / jump impulse)
Is_Grounded:     db  1         ; 1 = on floor, 0 = in air

;----------------
; Player Gravity 
;----------------
PlayerYVel:             db    0
IsGrounded:             db    0         ; 0 = No, 1 = Yes
IsOnLadder:             db    0         ; 0 = No, 1 = Yes
GRAVITY:                equ   1         ; Pixels per frame acceleration 
MAX_FALL_SPEED:         equ   3         ; Terminal velocity  
JUMP_IMPULSE:           equ   -7        ; Initial upward velocity (signed 8-bit)
fall_start_y:           dl    0         ; fall damage
max_fall_ht:            equ   112       ; trigger for lose life

; Easy/Hard Mode
easy_mode_active:       db    1         ; 0 = Normal (Hard), 1 = Easy
jump_float_timer:       db    0         ; 1 = Hold EASY_HOLD_VEL for 1 frame mid-arc
EASY_HOLD_VEL:          equ   -3        ; Hold velocity -3 for 1 extra frame -> +3px jump (31px total)


;---------------
; Player Vars
;---------------
player_is_alive:        db    1         ; 0 = No, 1 = Yes
MAX_LIVES:              equ   6
startPlayerLives:       equ   3         ; Start with 3 lives
player_x:               equ   Player_WorldX
player_y:               equ   Player_WorldY
is_moving:              db    0         ; 0 = not moving
IsOnPlatform:           db    0
move_timeout:           db    0         ; timer for movement
anim_frame:             db    4         ; frame 0 = looking down, 2 = right
anim_delay:             db    0         ; delay between frames
anim_speed:             equ   8         ; annimation speed
player_health:          db    0         ; current health
player_start_hp:        equ   20        ; start health
last_health:            db    0         ; Used to track changes
damage_cooldown:        db    0         ; cooldown after taking damage
damage_taken:           db    2         ; amount of damage to take
cooldown_time:          db    20        ; time to wait before taking damage again
player_saved_dir:       db    0         ; 2 = facing right
player_lives_rem:       db    0         ; players remaining lives
player_score:           dl    0         ; 16-bit score counter
player_coins:           db    0         ; Total coins collected
world_coins_collected:  db    0         ; Coins collected ONLY in the current world

;----------------
; Gimp / Enemy Variables
;----------------
;----------------
; Multi-Gimp Entity Pool Constants & Struct Offsets
;----------------
MAX_GIMPS:          equ   4         ; Up to 4 active Gimps per world
GIMP_STRUCT_SIZE:   equ   20        ; 20 bytes per Gimp instance
GIMP_BASE_SPRITE:   equ   3         ; Hardware Sprite IDs 3, 4, 5, 6

; Struct Offsets (indexed via IX)
G_ACTIVE:           equ   0         ; db: 0 = Inactive, 1 = Active
G_SPRITE_ID:        equ   1         ; db: Hardware Sprite ID (3..6)
G_WORLD_X:          equ   2         ; dl: 24-bit World X (0..2048)
G_WORLD_Y:          equ   5         ; dl: 24-bit World Y (0..240)
G_PATH_PTR:         equ   8         ; dl: 24-bit pointer to waypoint table
G_WP_IDX:           equ   11        ; db: Current waypoint index
G_TARGET_X:         equ   12        ; dl: 24-bit Target X
G_TARGET_Y:         equ   15        ; dl: 24-bit Target Y
G_SAVED_DIR:        equ   18        ; db: 0=Up, 1=Down, 2=Right, 3=Left
G_ANIM_FRAME:       equ   19        ; db: 0..3

; RAM Pool & Shared Timer
Gimp_Pool:          blkb  MAX_GIMPS * GIMP_STRUCT_SIZE
gimp_global_delay:  db    0

;----------------
; Multi-Blob Entity Pool Constants & Struct Offsets
;----------------
MAX_BLOBS:          equ   4         ; Up to 4 active Blobs per level
BLOB_STRUCT_SIZE:   equ   24        ; 24 bytes per Blob instance
BLOB_BASE_SPRITE:   equ   7         ; Hardware Sprite IDs 7, 8, 9, 10
BLOB_WAKE_DIST:     equ   96        ; Wake up when player is within 96px (6 tiles)

; Blob States
BLOB_STATE_IDLE:    equ   0         ; Sitting at spawn, playing frames 50..52
BLOB_STATE_ACTIVE:  equ   1         ; Awake, patrolling path, playing frames 53..60
BLOB_STATE_ANGRY:   equ   2         ; Hit player, locked on red frame 61

; Struct Offsets (indexed via IX)
B_ACTIVE:           equ   0         ; db: 0 = Inactive, 1 = Active
B_SPRITE_ID:        equ   1         ; db: Hardware Sprite ID (7..10)
B_STATE:            equ   2         ; db: 0 = Idle, 1 = Active, 2 = Angry (Hit)
B_SPAWN_X:          equ   3         ; dl: 24-bit Spawn World X
B_SPAWN_Y:          equ   6         ; dl: 24-bit Spawn World Y
B_WORLD_X:          equ   9         ; dl: 24-bit Current World X
B_WORLD_Y:          equ   12        ; dl: 24-bit Current World Y
B_PATH_PTR:         equ   15        ; dl: 24-bit pointer to patrol waypoint table
B_WP_IDX:           equ   18        ; db: Current waypoint index
B_TARGET_X:         equ   19        ; dl: 24-bit Target X
B_TARGET_Y:         equ   22        ; dw: 16-bit Target Y (0..240 fits in 16 bits)

; RAM Pool & Shared Animation Counter
Blob_Pool:          blkb  MAX_BLOBS * BLOB_STRUCT_SIZE
blob_global_delay:  db    0
blob_global_frame:  db    0         ; 0..7 shared animation tick

; Waypoint System Variables
gimp_path_ptr:          dl    0         ; Address of current level path table
gimp_waypoint_idx:      db    0         ; Current waypoint index
target_waypoint_x:      dl    0         ; Current target X
target_waypoint_y:      dl    0         ; Current target Y

tileID:                 db    0
;----------------------------------
; Tile IDs for collision detection
;----------------------------------

skyTile:                equ   100        ; tile ID for sky tile
floorTile:              equ   101        ; tile ID for floor tile
wall1Tile:              equ   102
wallTile:               equ   103        ; tile ID for wall tile
bedrock2Tile:           equ   104
box1Tile:               equ   105        ; tile ID for box1 (?) tile
box2Tile:               equ   106        ; tile ID for box2 (!) tile
treeTopTile:            equ   107
treeMidTile:            equ   108
treeBotTile:            equ   109
bushBigTile:            equ   110
bushMidTile:            equ   111
bushSmallTile:          equ   112
bushFlowersTile:        equ   113
bridge1Tile:            equ   114        ; tile ID for bridge tile
bridge2Tile:            equ   115        ; tile ID for bridge tile 
bridge3Tile:            equ   116        ; tile ID for bridge tile 
crateTile:              equ   117
ladder1Tile:            equ   118        ; tile ID for ladder1 tile 
ladder2Tile:            equ   119        ; tile ID for ladder2 tile
ladder3Tile:            equ   120        ; tile ID for ladder3 tile
splatformTile:          equ   121
lplatformTile:          equ   122
rplatformTile:          equ   123
whiteTile:              equ   124
cloudTile:              equ   125
waterTile:              equ   126        ; tile ID for water / hazard
signTile:               equ   127
greenBottleTile:        equ   128
yellowBottleTile:       equ   129
blueBottleTile:         equ   130
purpleBottleTile:       equ   131
coinTile:               equ   132        ; Map ID 132 for a coin
coinTile2:              equ   133
coinTile3:              equ   134
coinTile4:              equ   135
coinTile5:              equ   136
coinTile6:              equ   137
coinTile7:              equ   138
coinTile8:              equ   139
coinTile9:              equ   140
coinTile10:             equ   141
coinTile11:             equ   142
coinTile12:             equ   143
shroomTile:             equ   144        ; Shroom tile ID (door tile ID)
playerTile:             equ   145        ; tile ID for player tile
gimpTile:               equ   146        ; tile ID for gimp tile
blackTile:              equ   147        ; tile ID for black tile
doorTile:               equ   148
; Fruit Tile/Buffer id's
greenAppleTile:         equ   149
greenPearTile:          equ   150
greenGrapesTile:        equ   151
orangeAppleTile:        equ   152
orangePearTile:         equ   153
orangeGrapesTile:       equ   154
pinkAppleTile:          equ   155
pinkPearTile:           equ   156
PurpleGrapesTile:       equ   157        
redAppleTile:           equ   158        
redPearTile:            equ   159        
redGrapesTile:          equ   160 
portalTile:             equ   161
darkBlueTile:           equ   162
; Cave
greyTile:               equ   163
iceFloorTile:           equ   164        
iceBlockTile:           equ   165        
caveWall1Tile:          equ   166        
caveBedrockTile:        equ   167
snowFloorTile:          equ   168
caveWall2Tile:          equ   169
caveBox1Tile:           equ   170
caveBox2Tile:           equ   171
bigRedShroomTile:       equ   172
smallRedShroomTile:     equ   173
bigYellowShroomTile:    equ   174
smallYellowShroomTile:  equ   175
bigPurpleShroomTile:    equ   176
smallPurpleShroomTile:  equ   177
bigGreenShroomTile:     equ   178
smallGreenShroomTile:   equ   179        
orangeTile:             equ   180        
lavaBigTile:            equ   181        
lavaSmallTile:          equ   182
cavePlatformTile:       equ   183
portalTile2:            equ   184
buntyTile:              equ   185
denisTile:              equ   186
; UI KEYBOARD KEY TILES
keyArrowUpTile:         equ   187
keyArrowDownTile:       equ   188
keyArrowLeftTile:       equ   189
keyArrowRightTile:      equ   190
keyLeftideSpaceTile:    equ   191
keyRightideSpaceTile:   equ   192
key1Tile:               equ   193
key2Tile:               equ   194
keyCTile:               equ   195
keyITile:               equ   196
keyMTile:               equ   197
keyPTile:               equ   198
keySTile:               equ   199
cursorTile:             equ   200
skyWallTile:            equ   201

current_sky_col:        db    sky_blue
current_sky_tile:       db    skyTile
current_platform_tile:  db    splatformTile

portal_anim_frame:      db    0         ; 0 = portalTile (161), 1 = portalTile2 (184)

; Steady Eddy Logo
hudHeader:              equ   254        ; Hud Header ID ()

;============================================================

; ==================================
; Item Score Values
; ==================================

SCORE_COIN:             equ   5
SCORE_GREEN_APPLE:      equ   1
SCORE_GREEN_PEAR:       equ   2
SCORE_GREEN_GRAPES:     equ   3
SCORE_ORANGE_APPLE:     equ   4
SCORE_ORANGE_PEAR:      equ   5
SCORE_ORANGE_GRAPES:    equ   6
SCORE_PINK_APPLE:       equ   7
SCORE_PINK_PEAR:        equ   8
SCORE_PURPLE_GRAPES:    equ   9
SCORE_RED_APPLE:        equ   10
SCORE_RED_PEAR:         equ   11
SCORE_RED_GRAPES:       equ   12

Fruit_Score_Table:
    .db SCORE_GREEN_APPLE, SCORE_GREEN_PEAR, SCORE_GREEN_GRAPES
    .db SCORE_ORANGE_APPLE, SCORE_ORANGE_PEAR, SCORE_ORANGE_GRAPES
    .db SCORE_PINK_APPLE, SCORE_PINK_PEAR, SCORE_PURPLE_GRAPES
    .db SCORE_RED_APPLE, SCORE_RED_PEAR, SCORE_RED_GRAPES

;----------------------------
; Dynamic Platform Variables
;----------------------------
;----------------
; Multi-Platform Entity Pool Constants & Struct Offsets
;----------------
MAX_PLATFORMS:      equ   6         ; Up to 6 active moving platforms per world
PLAT_STRUCT_SIZE:   equ   18        ; 18 bytes per platform instance
PLAT_BASE_SPRITE:   equ   11        ; Hardware Sprite IDs 11, 12, 13, 14, 15, 16

; Struct Offsets (indexed via IX)
P_ACTIVE:           equ   0         ; db: 0 = Inactive, 1 = Active
P_SPRITE_ID:        equ   1         ; db: Hardware Sprite ID (11..14)
P_AXIS:             equ   2         ; db: 0 = Horizontal (X), 1 = Vertical (Y)
P_DIR:              equ   3         ; db: 0=Up, 1=Down, 2=Right, 3=Left
P_SPEED:            equ   4         ; db: Pixels per frame (e.g., 1)
P_MIN_BOUND:        equ   5         ; dl: 24-bit Min World X or Y bound
P_MAX_BOUND:        equ   8         ; dl: 24-bit Max World X or Y bound
P_WORLD_X:          equ   11        ; dl: 24-bit Current World X
P_WORLD_Y:          equ   14        ; dl: 24-bit Current World Y
P_CARRYING:         equ   17        ; db: 1 if Eddy is currently standing on THIS platform

; RAM Pool
Platform_Pool:      blkb  MAX_PLATFORMS * PLAT_STRUCT_SIZE

; OLD
sPlatform_is_active:    db    0        ; 0 = No, 1 = Yes
sPlatform_x:            dl    0        ; 3 bytes (24-bit)
sPlatform_y:            dl    0        ; 3 bytes (24-bit)
sPlatform_axis:         db    0        ; 0 = Horizontal (X), 1 = Vertical (Y)
platform_dir:           db    0        ; 2=Right, 3=Left, 0=Up, 1=Down
sPlatformSpeed:         db    0
sPlatformFrame:         db    50       ; Tile ID 50
sPlatform_min_bound:    db    0        ; Min X or Min Y boundary
sPlatform_max_bound:    db    0        ; Max X or Max Y boundary
;--------------------------
; Coin Animation Variables
;--------------------------
coin_base_tile:         db    32        ; First frame (Tile ID 32)
coin_num_frames:        db    12        ; 12 animation tiles (32 to 43)
coin_frame_index:       db    0         ; Current frame index (0 to 11)
coin_anim_speed:        db    6         ; Frame delay counter threshold (adjust to speed up/slow down)
coin_anim_timer:        db    0         ; Frame delay timer
;-----------------------
; Shroom/Portal Variables
;-----------------------
shroom_is_active:       db    0         ; 0 = No, 1 = Yes
shroom_spawn_x:         dl    0
shroom_spawn_y:         dl    0
shroom_coin_count:      db    0

;-----------------------
; Bottle & Portal Doors
;-----------------------
current_portal_ptr:     dl    0         ; Pointer to active world's portal list
portal_cooldown:        db    0         ; Prevents instant re-triggering after teleport

Last_CamX_Pixels:       dl    $FFFFFF   ; Forces full render on frame 1
map_dirty:              db    2         ; 2 = Sync both double buffers
coin_dirty:             db    0         ; 2 = Sync animated coin frame across both buffers
coin_anim_ticked:       db    0         ; 1 = Coin animation frame advanced this tick
last_selected_tile:     db    0         ; Cached VDP buffer ID
Player_Bitmap_ID:       db    4         ; Current resolved VDP bitmap buffer ID (1..16)

; HUD Dual-Buffer Sync Tracking
hud_dirty:              db    2         ; 2 = Sync HUD across both buffers
Last_Hud_Score:         dl    $FFFFFF
Last_Hud_Coins:         db    $FF
Last_Hud_World:         db    $FF
Last_Hud_Lives:         db    $FF

game_speed:             db 64       ; Real-time speed dial (64 = 30 Hz, 80 = ~37 Hz, 96 = 45 Hz, 128 = 60 Hz)
speed_accum:            db 0
last_vblank_tick:       db 0
Active_BackBuf:         db    0         ; 0 = Buffer A, 1 = Buffer B
BufA_CamX:              dl    0         ; Stored CamX_Pixels for Buffer A
BufB_CamX:              dl    0         ; Stored CamX_Pixels for Buffer B

; Single-tile dual-buffer redraw queue (4 slots x 3 bytes: Col, Row, PassesLeft)
TILE_QUEUE_SIZE:        equ   16
Tile_Redraw_Queue:      ds    16 * 2

; Sprite Hardware State Caches (17 sprites: IDs 0..16)
Sprite_Visible_Cache:   ds    17        ; 0 = Hidden, 1 = Visible
Sprite_Frame_Cache:     ds    17        ; Last sent 0-based sprite frame index
Sprite_X_Cache:         ds    34        ; Last sent 16-bit Screen X per sprite (17 * 2 bytes)
Sprite_Y_Cache:         ds    17        ; Last sent 8-bit Screen Y per sprite (17 * 1 byte)

Active_MapData:         ds    MAP_WIDTH * MAP_HEIGHT   ; 1920-byte active world workspace
ram_buffer:             ds    4096       ; 4096 bytes

start_here:
    ; Setup
    CLEAR_ALL_BUFFERS           ; from mainSubs.inc
    call Init_Display           ; from mainSubs.inc  mode 8 is 320x240 pixels, 64 colours
    call setupIO                ; set the io pins to input for the joystick

    ld a, isDebugActive
    ld (debug_is_active), a

    ld a, 1
    ld (hud_is_active), a       ; HUD info 1= active, 0=inactive
    ld (player_is_alive), a     ; Player is alive 1= active, 0=inactive
    ld a, startPlayerLives
    ld (player_lives_rem), a    ; start with 3 lives
    
    ; --- RUN LOADING & OPTIONS SCREEN ---
    ; Displays "Loading...", calls Load_All_Assets, waits for Enter 
    call Show_Options_Screen       

    ; Start World
    ld a, (starting_world)
    ld (current_world_id), a    ; default starting world_01 = world 1
    call Start_Fresh_World
    call Hide_All_Sprites

    V_SYNC                      ; swap buffers
    
    call MainGameLoop           ; from main.asm
    
    ret
