; =========================================================================
; File: playSounds.inc
; Description: Native VDP synthesized sound effects on Audio Channel 1 and
;              three-part streaming Title/Game Over BGM on Channel 2.
; =========================================================================

; -------------------------------------------------------------------------
; playJump: Upward square-wave pitch sweep (140 ms)
; -------------------------------------------------------------------------
playJump:
    ld   hl, startJumpSound
    ld   bc, endJumpSound - startJumpSound
    rst.lil $18
    ret
startJumpSound:
    .db 23, 0, $85, 1, 4, 0             ; Ch 1: Waveform 0 (Square)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 5, 110                          ;   Attack 5ms, Decay 110ms
    .db 20                              ;   Sustain level 20
    .dw 25                              ;   Release 25ms
    .db 23, 0, $85, 1, 7, 1, 1, 0       ; Ch 1: Stepped Freq Env (1 phase)
    .dw 14                              ;   Step length: 14ms
    .dw 36, 10                          ;   +36 Hz x 10 steps (220 -> 580 Hz)
    .db 23, 0, $85, 1, 0, 90            ; Ch 1: Play Note, Vol 90
    .dw 220, 140                        ;   Start 220 Hz, Duration 140ms
endJumpSound:

; -------------------------------------------------------------------------
; playCoin: Bright 8-bit E6 -> A6 two-note chime (200 ms)
; -------------------------------------------------------------------------
playCoin:
    ld   hl, startCoinSound
    ld   bc, endCoinSound - startCoinSound
    rst.lil $18
    ret
startCoinSound:
    .db 23, 0, $85, 1, 4, 0             ; Ch 1: Waveform 0 (Square)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 2, 140                          ;   Attack 2ms, Decay 140ms
    .db 40                              ;   Sustain level 40
    .dw 58                              ;   Release 58ms
    .db 23, 0, $85, 1, 7, 1, 1, 0       ; Ch 1: Stepped Freq Env (1 phase)
    .dw 65                              ;   Step length: 65ms
    .dw 441, 1                          ;   Jump +441 Hz at 65ms (1319 -> 1760 Hz)
    .db 23, 0, $85, 1, 0, 95            ; Ch 1: Play Note, Vol 95
    .dw 1319, 200                       ;   Start E6 (1319 Hz), Duration 200ms
endCoinSound:

; -------------------------------------------------------------------------
; playLaser: Potion / bottle unlock downward sawtooth zap (180 ms)
; -------------------------------------------------------------------------
playLaser:
    ld   hl, startLaser
    ld   bc, endLaser - startLaser
    rst.lil $18
    ret
startLaser:
    .db 23, 0, $85, 1, 4, 2             ; Ch 1: Waveform 2 (Sawtooth)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 2, 140                          ;   Attack 2ms, Decay 140ms
    .db 25                              ;   Sustain level 25
    .dw 40                              ;   Release 40ms
    .db 23, 0, $85, 1, 7, 1, 1, 0       ; Ch 1: Stepped Freq Env (1 phase)
    .dw 15                              ;   Step length: 15ms
    .dw -70, 12                         ;   -70 Hz x 12 steps (1100 -> 260 Hz)
    .db 23, 0, $85, 1, 0, 95            ; Ch 1: Play Note, Vol 95
    .dw 1100, 180                       ;   Start 1100 Hz, Duration 180ms
endLaser:

; -------------------------------------------------------------------------
; playWater: White-noise splash burst (360 ms)
; -------------------------------------------------------------------------
playWater:
    ld   hl, startWaterSound
    ld   bc, endWaterSound - startWaterSound
    rst.lil $18
    ret
startWaterSound:
    .db 23, 0, $85, 1, 4, 4             ; Ch 1: Waveform 4 (Noise)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 15, 240                         ;   Attack 15ms, Decay 240ms
    .db 20                              ;   Sustain level 20
    .dw 105                             ;   Release 105ms
    .db 23, 0, $85, 1, 7, 0             ; Ch 1: Disable Freq Env
    .db 23, 0, $85, 1, 0, 100           ; Ch 1: Play Noise, Vol 100
    .dw 450, 360                        ;   Noise clock 450 Hz, Duration 360ms
endWaterSound:

; -------------------------------------------------------------------------
; playPorting: Magical sine-wave vibrato warble (520 ms)
; -------------------------------------------------------------------------
playPorting:
    ld   hl, startPortingSound
    ld   bc, endPortingSound - startPortingSound
    rst.lil $18
    ret
startPortingSound:
    .db 23, 0, $85, 1, 4, 3             ; Ch 1: Waveform 3 (Sine)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 15, 360                         ;   Attack 15ms, Decay 360ms
    .db 65                              ;   Sustain level 65
    .dw 145                             ;   Release 145ms
    .db 23, 0, $85, 1, 7, 1, 2, 1       ; Ch 1: Stepped Freq Env (2 phases, repeat)
    .dw 18                              ;   Step length: 18ms
    .dw 95, 2                           ;   Phase 1: +95 Hz x 2
    .dw -75, 2                          ;   Phase 2: -75 Hz x 2
    .db 23, 0, $85, 1, 0, 110           ; Ch 1: Play Note, Vol 110
    .dw 420, 520                        ;   Start 420 Hz, Duration 520ms
endPortingSound:

; -------------------------------------------------------------------------
; playDeath: Retro "AAAHHHGGGG!" gravelly downward groan (650 ms)
; -------------------------------------------------------------------------
playDeath:
    ld   hl, startDeathSound
    ld   bc, endDeathSound - startDeathSound
    rst.lil $18
    ret
startDeathSound:
    .db 23, 0, $85, 1, 4, 2             ; Ch 1: Waveform 2 (Sawtooth)
    .db 23, 0, $85, 1, 6, 1             ; Ch 1: ADSR Volume Envelope
    .dw 15, 450
    .db 40
    .dw 185
    .db 23, 0, $85, 1, 7, 1, 2, 0       ; Ch 1: 2-phase pitch drop
    .dw 20                              ;   Step length: 20ms
    .dw -5, 10                          ;   Phase 1: 330 -> 280 Hz
    .dw -10, 20                         ;   Phase 2: 280 -> 80 Hz
    .db 23, 0, $85, 1, 0, 110
    .dw 330, 650
endDeathSound:

; =========================================================================
; Title & Game Over Background Music (Channel 2, Samples -5..-7)
; Exact 16 kHz byte-to-ms durations & 30 Hz (33.33 ms/tick) frame counts:
;   Part 1 (-5): 25,654 bytes = 1,603 ms -> 48 ticks
;   Part 2 (-6): 31,335 bytes = 1,958 ms -> 59 ticks
;   Part 3 (-7): 26,897 bytes = 1,681 ms -> 50 ticks
; =========================================================================
playBgmPart1:
    ld   hl, startBgm1Sound
    ld   bc, endBgm1Sound - startBgm1Sound
    rst.lil $18
    ret
startBgm1Sound:
    .db 23, 0, $85, 2, 4, -5            ; Ch 2: Sample -5
    .db 23, 0, $85, 2, 0, 80            ; Ch 2: Play Note, Vol 80
    .dw 125, 1603
endBgm1Sound:

playBgmPart2:
    ld   hl, startBgm2Sound
    ld   bc, endBgm2Sound - startBgm2Sound
    rst.lil $18
    ret
startBgm2Sound:
    .db 23, 0, $85, 2, 4, -6            ; Ch 2: Sample -6
    .db 23, 0, $85, 2, 0, 80            ; Ch 2: Play Note, Vol 80
    .dw 125, 1958
endBgm2Sound:

playBgmPart3:
    ld   hl, startBgm3Sound
    ld   bc, endBgm3Sound - startBgm3Sound
    rst.lil $18
    ret
startBgm3Sound:
    .db 23, 0, $85, 2, 4, -7            ; Ch 2: Sample -7
    .db 23, 0, $85, 2, 0, 80            ; Ch 2: Play Note, Vol 80
    .dw 125, 1681
endBgm3Sound:

stopTitleMusic:
    ld   hl, stopBgmSound
    ld   bc, endBgmSoundStop - stopBgmSound
    rst.lil $18
    ret
stopBgmSound:
    .db 23, 0, $85, 2, 0, 0             ; Ch 2: Volume 0 (Mute)
    .dw 0, 0
endBgmSoundStop:

; -------------------------------------------------------------------------
; Update_Title_BGM
; Advances the 3-part BGM loop on Channel 2 (called at 30 Hz from Title & GO).
; -------------------------------------------------------------------------
Update_Title_BGM:
    ld   hl, (bgm_timer)
    dec  hl
    ld   (bgm_timer), hl
    ld   a, h
    or   l
    ret  nz

    ld   a, (bgm_current_part)
    or   a
    jr   z, .trigger_part1
    cp   1
    jr   z, .trigger_part2
    jr   .trigger_part3

.trigger_part1:
    call playBgmPart1
    ld   hl, 48                         ; 48 * 33.33ms = 1,600ms (matches 1,603ms)
    ld   (bgm_timer), hl
    ld   a, 1
    ld   (bgm_current_part), a
    ret

.trigger_part2:
    call playBgmPart2
    ld   hl, 59                         ; 59 * 33.33ms = 1,967ms (matches 1,958ms)
    ld   (bgm_timer), hl
    ld   a, 2
    ld   (bgm_current_part), a
    ret

.trigger_part3:
    call playBgmPart3
    ld   hl, 50                         ; 50 * 33.33ms = 1,667ms (matches 1,681ms)
    ld   (bgm_timer), hl
    xor  a
    ld   (bgm_current_part), a
    ret

