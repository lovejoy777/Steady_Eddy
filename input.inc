; =========================================================================
; File: input.inc
; Description: MOS keyboard matrix polling, dynamic key bindings, and
;              Agon GPIO Port C/D Atari joystick initialization & readers.
; =========================================================================

; -------------------------------------------------------------------------
; Keyboard Matrix Offsets (IX + Byte Offset, Bit Number)
; -------------------------------------------------------------------------
KEY_UP_BYTE:    EQU $07    ; Up Cursor
KEY_UP_BIT:     EQU 1
KEY_DOWN_BYTE:  EQU $05    ; Down Cursor
KEY_DOWN_BIT:   EQU 1
KEY_LEFT_BYTE:  EQU $03    ; Left Cursor
KEY_LEFT_BIT:   EQU 1
KEY_RIGHT_BYTE: EQU $0F    ; Right Cursor
KEY_RIGHT_BIT:  EQU 1
KEY_SPACE_BYTE: EQU $0C    ; Jump (Space)
KEY_SPACE_BIT:  EQU 2
KEY_X_BYTE:     EQU $08    ; Fire / Action (X)
KEY_X_BIT:      EQU 2
KEY_ESC_BYTE:   EQU $0E    ; Quit to MOS (Escape)
KEY_ESC_BIT:    EQU 0
KEY_ENTER_BYTE: EQU $09    ; Confirm / Start (Enter)
KEY_ENTER_BIT:  EQU 1
KEY_C_BYTE:     EQU $0A    ; Credits Screen (C)
KEY_C_BIT:      EQU 2
KEY_M_BYTE:     EQU $0C    ; 'E' key (Easy/Normal Mode toggle)
KEY_M_BIT:      EQU 5

KEY_1_BYTE:     EQU $06    ; '1' key (Cheat: Start in World 1)
KEY_1_BIT:      EQU 0
KEY_2_BYTE:     EQU $06    ; '2' key (Cheat: Start in World 2)
KEY_2_BIT:      EQU 1

KEY_P_BYTE:     EQU $06    ; 'P' key (Menu: Play)
KEY_P_BIT:      EQU 7
KEY_S_BYTE:     EQU $0A    ; 'S' key (Menu: Story)
KEY_S_BIT:      EQU 1
KEY_I_BYTE:     EQU $04    ; 'I' key (Menu: Instructions)
KEY_I_BIT:      EQU 5

; -------------------------------------------------------------------------
; Dynamic Key Bindings (Byte Offset, Bit Number)
; -------------------------------------------------------------------------
bind_up_byte:      db KEY_UP_BYTE
bind_up_bit:       db KEY_UP_BIT

bind_down_byte:    db KEY_DOWN_BYTE
bind_down_bit:     db KEY_DOWN_BIT

bind_left_byte:    db KEY_LEFT_BYTE
bind_left_bit:     db KEY_LEFT_BIT

bind_right_byte:   db KEY_RIGHT_BYTE
bind_right_bit:    db KEY_RIGHT_BIT

bind_jump_byte:    db KEY_SPACE_BYTE
bind_jump_bit:     db KEY_SPACE_BIT

bind_fire_byte:    db KEY_X_BYTE
bind_fire_bit:     db KEY_X_BIT

bind_escape_byte:  db KEY_ESC_BYTE
bind_escape_bit:   db KEY_ESC_BIT

bind_enter_byte:   db KEY_ENTER_BYTE
bind_enter_bit:    db KEY_ENTER_BIT

bind_credits_byte: db KEY_C_BYTE
bind_credits_bit:  db KEY_C_BIT

bind_easy_byte:    db KEY_M_BYTE
bind_easy_bit:     db KEY_M_BIT

bind_w1_byte:      db KEY_1_BYTE
bind_w1_bit:       db KEY_1_BIT

bind_w2_byte:      db KEY_2_BYTE
bind_w2_bit:       db KEY_2_BIT

bind_play_byte:    db KEY_P_BYTE
bind_play_bit:     db KEY_P_BIT

bind_story_byte:   db KEY_S_BYTE
bind_story_bit:    db KEY_S_BIT

bind_instr_byte:   db KEY_I_BYTE
bind_instr_bit:    db KEY_I_BIT

; =========================================================================
; Check_Action_Key
; Input:  HL = Address of key binding pair (e.g. bind_jump_byte)
; Output: NZ if key is held, Z if released
; =========================================================================
Check_Action_Key:
    ld   b, (hl)
    inc  hl
    ld   c, (hl)
    jp   Is_Key_Held_Matrix

; -------------------------------------------------------------------------
; Is_Key_Held_Matrix
; Input:  B = Matrix Byte Offset, C = Bit Number (0..7)
; Output: NZ if pressed, Z if released
; -------------------------------------------------------------------------
Is_Key_Held_Matrix:
    push ix
    push bc

    ld   a, $1E
    rst.lil $08                 ; IX = Pointer to MOS virtual key matrix

    push ix
    pop  hl
    ld   de, 0
    ld   e, b
    add  hl, de
    push hl
    pop  ix

    ld   a, (ix + 0)
    pop  bc

    ld   b, a
    ld   a, 1
    inc  c
_mask_loop:
    dec  c
    jr   z, _do_test
    add  a, a
    jr   _mask_loop
_do_test:
    and  b
    pop  ix
    ret

; =========================================================================
; Unified Keyboard + Joystick Input Checks
; Output: NZ if EITHER keyboard binding OR joystick is active, Z if neither
; =========================================================================
Check_Up_Input:
    ld   hl, bind_up_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickUp
    jr   z, .input_active
    xor  a
    ret

Check_Down_Input:
    ld   hl, bind_down_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickDown
    jr   z, .input_active
    xor  a
    ret

Check_Left_Input:
    ld   hl, bind_left_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickLeft
    jr   z, .input_active
    xor  a
    ret

Check_Right_Input:
    ld   hl, bind_right_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickRight
    jr   z, .input_active
    xor  a
    ret

Check_Jump_Input:
    ld   hl, bind_jump_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickBtn1
    jr   z, .input_active
    xor  a
    ret

Check_Fire_Input:
    ld   hl, bind_fire_byte
    call Check_Action_Key
    ret  nz
    call checkJoystickBtn2
    jr   z, .input_active
    xor  a
    ret

.input_active:
    or   1
    ret

; =========================================================================
; Agon GPIO Joystick Readers (Active-Low: Z = Pressed, NZ = Released)
; =========================================================================
checkJoystickUp:
    ld   a, 0
    or   a
    in   a, (158)               ; Port C: Up (Bit 1)
    bit  1, a
    ret

checkJoystickDown:
    ld   a, 0
    or   a
    in   a, (158)               ; Port C: Down (Bit 3)
    bit  3, a
    ret

checkJoystickLeft:
    ld   a, 0
    or   a
    in   a, (158)               ; Port C: Left (Bit 5)
    bit  5, a
    ret

checkJoystickRight:
    ld   a, 0
    or   a
    in   a, (158)               ; Port C: Right (Bit 7)
    bit  7, a
    ret

checkJoystickBtn1:
    ld   a, 0
    or   a
    in   a, (162)               ; Port D: Fire Button 1 (Bit 5)
    bit  5, a
    ret

checkJoystickBtn2:
    ld   a, 0
    or   a
    in   a, (162)               ; Port D: Fire Button 2 (Bit 7)
    bit  7, a
    ret

; -------------------------------------------------------------------------
; setupIO
; Configures eZ80 GPIO Ports C and D as inputs for Agon joystick ports.
; -------------------------------------------------------------------------
setupIO:
    ld   a, 0
    out0 (158), a
    ld   a, $FF
    out0 (159), a
    ld   a, 0
    out0 (160), a
    ld   a, 0
    out0 (161), a

    ld   a, 0
    out0 (162), a
    ld   a, $FF
    out0 (163), a
    ld   a, 0
    out0 (164), a
    ret