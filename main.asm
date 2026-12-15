; =========================================================================
; File: main.asm
; Description: Primary 30/60 Hz gameplay loop and clean MOS exit handler.
; =========================================================================

FRAME_VBLANKS:      equ 2           ; Sysvar time delta per frame (2 = 30 FPS)

; -------------------------------------------------------------------------
; MainGameLoop
; Core frame loop:
;   1. Checks for Game Over (0 lives) or ESC exit to MOS
;   2. Waits for steady VBLANK interval via MOS sysvar_time
;   3. Steps physics, player input/animation, and enemy/platform AI
;   4. Processes item/portal triggers, camera scrolling, and map/sprite render
; -------------------------------------------------------------------------
MainGameLoop:
    ; Branch to Game Over if player has no lives left
    ld   a, (player_lives_rem)
    or   a
    jp   z, Show_Game_Over_Screen

    ; Check Escape key to quit back to MOS
    ld   hl, bind_escape_byte
    call Check_Action_Key
    jr   nz, exit_back_to_mos

    ; Wait for FRAME_VBLANKS centiseconds (+2 per 60Hz VBLANK)
    MOSCALL $08                     ; IX = Pointer to MOS system variables
    ld   hl, last_vblank_tick
.wait_vblank:
    ld   a, (ix + 0)                ; Low byte of sysvar_time
    ld   b, a
    sub  (hl)
    cp   FRAME_VBLANKS
    jr   c, .wait_vblank
    ld   (hl), b

    ; Cap catch-up delta to 1 VBLANK (2 centiseconds) so camera never jumps >16px
    cp   3
    jr   c, .sim_tick_loop
    ld   a, 2

.sim_tick_loop:
    push af

    ; Fractional speed accumulator (game_speed / 256 ticks per centisecond)
    ld   a, (game_speed)
    ld   b, a
    ld   a, (speed_accum)
    add  a, b
    ld   (speed_accum), a
    jr   nc, .next_sim_tick

    call UpdatePhysics
    call Movement_anim
    call Update_All_Gimps
    call Update_All_Blobs
    call Update_All_Platforms

.next_sim_tick:
    pop  af
    dec  a
    jr   nz, .sim_tick_loop

    ; Process triggers, camera deadzone, and retained tile/sprite rendering
    call Check_Bottle_Collection
    call Check_Fruit_Collection
    call Check_Portal_Collision
    call Update_Coin_Animation
    call UpdateDeadZone
    call Update_Camera
    call Smart_Render_Map

    jp   MainGameLoop

; -------------------------------------------------------------------------
; exit_back_to_mos
; Clears VDP buffers, restores text Mode 0, and resets cleanly to MOS.
; -------------------------------------------------------------------------
exit_back_to_mos:
    CLEAR_ALL_BUFFERS
    SET_MODE 0
    SHOW_CURSOR
    SET_TXT_BG_COL black
    SET_TXT_COL bright_white
    CLG
    CLS

    ld   hl, 0
    RST  00h