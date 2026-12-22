; The shots of a spell between caster and target.
; 
; Up to three share the caster's record, at $E110, $E120 and $E130: 0 kind (0
; none), 2 heading, 3 speed, 4 frames to wait, 5 top speed, 6 the target's
; record, 8 and $0A place from the caster, $0C and $0D parts of a dot left over
; across and down.

; @routine C1:894D MagicTrailAim
; WHAT IT DOES: The script of a trailing spell starts over: one more point is set, and two follow.
; HOW: $E124 counts the frames of the script; at 2 and at 0 MagicTrailTurn sets a point too.
; WAITS: no.
; Entry: the caster's record. Exit: as MagicTrailPoint.
    %at($C1894D, $C1894D)
MagicTrailAim:
    lda.b #$05
    sta.w second_shot_wait,x

; @routine C1:8952 MagicTrailPoint
; WHAT IT DOES: Sets the next of the three points of a trailing spell, nearer to its target, and lets the
; spell land once a point is there.
; HOW: The points are used in turn, $E11E ($00, $10, $20) says which is next. It is the point before it
; plus the way to the target, at most 30 dots each way. The carry of the caster's own line goes into the
; sum of the point's line, which so is a dot too low as a rule. When less than 8 dots are left each way,
; or the target is out of play, the spell lands. The second target follows, then the third; without
; another the shots are over. A target that throws the spell back is replaced by the one it is thrown at
; and there are no others after it.
; WAITS: no.
; Entry: the caster's record. Exit: junk in a and the low byte of the last target's record or of what the
; landing left in y.
    %at($C18952, $C18952)
MagicTrailPoint:
    lda.w object_free_pause,x
    sta.b scratch_o
    sec
    sbc.b #$10
    bpl .L1
    lda.b #$20
.L1:
    sta.b scratch_m
    stz.b scratch_n
    stz.b scratch_p
    rep #$20
    txa
    ora.b scratch_m
    tay
    lda.w object_free_x,y
    clc
    adc.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_screen_y,x
    adc.w object_free_y,y
    sta.b scratch_g
    phy
    ldy.w object_chain_shown,x
    lda.w object_height,y
    and.w #$007F
    clc
    adc.w object_lift,y
    eor.w #$FFFF
    sec
    adc.w object_screen_y,y
    sec
    sbc.b scratch_g
    sta.b scratch_g
    lda.w object_screen_x,y
    sec
    sbc.b scratch_e
    sta.b scratch_e
    ply
    phx
    txa
    ora.b scratch_o
    tax
    lda.b scratch_e
    bpl .L2
    cmp.w #$FFE2
    bcs .L3
    lda.w #$FFE2
    bra .L3
.L2:
    cmp.w #$001E
    bcc .L3
    lda.w #$001E
.L3:
    clc
    adc.w object_free_x,y
    sta.w object_free_x,x
    lda.b scratch_g
    bpl .L4
    cmp.w #$FFE2
    bcs .L5
    lda.w #$FFE2
    bra .L5
.L4:
    cmp.w #$001E
    bcc .L5
    lda.w #$001E
.L5:
    clc
    adc.w object_free_y,y
    sta.w object_free_y,x
    plx
    sep #$20
    lda.w object_free_pause,x
    clc
    adc.b #$10
    cmp.b #$30
    bcc .L6
    lda.b #$00
.L6:
    sta.w object_free_pause,x
    rep #$20
    lda.b scratch_e
    bpl .L7
    eor.w #$FFFF
.L7:
    cmp.w #$0008
    bcs .L9
    lda.b scratch_g
    bpl .L8
    eor.w #$FFFF
.L8:
    cmp.w #$0008
    bcc .L10
.L9:
    sep #$20
    ldy.w object_chain_shown,x
    lda.w object_state,y
    beq .L10
    bmi .L10
    rts
.L10:
    ldy.w object_chain_shown,x
    phx
    jsr.w MagicSpellLand
    plx
    stx.b object_now
    bcs .L12
    rep #$20
    lda.w second_shot_target,x
    bpl .L11
    stz.w shot_kind,x
    stz.w second_shot_kind,x
    stz.w third_shot_kind,x
    rts
.L11:
    sta.w object_chain_shown,x
    lda.w third_shot_target,x
    sta.w second_shot_target,x
    lda.w #$8000
    sta.w third_shot_target,x
    rts
.L12:
    rep #$20
    sta.w object_chain_shown,x
    sep #$20
    lda.b #$80
    sta.w second_shot_target+1,x
    sta.w third_shot_target+1,x
    rts

; @routine C1:8A61 MagicTrailPrepare
; WHAT IT DOES: Prepares a spell that comes at its target as a trail of three points.
; HOW: A second or third target that is the same as the first is dropped; the word that is cleared is
; the shot's kind and power, which are set again at once, so in truth nothing is dropped. The angles
; start at 0, 8 and 16 with 4 as the step, the points one behind the other, 12 and 30 dots before the
; caster. Sixteen words of the tile list at $C060, from half the record's offset on, become empty tiles.
; WAITS: no.
; Entry: the caster's record. Exit: junk in a, the carry set.
    %at($C18A61, $C18A61)
MagicTrailPrepare:
    lda.w third_shot_target+1,x
    cmp.w object_chain_left,x
    bne .L1
    stz.w third_shot_kind,x
.L1:
    lda.w second_shot_target+1,x
    cmp.w object_chain_left,x
    bne .L2
    stz.w second_shot_kind,x
.L2:
    rep #$20
    lda.w shot_kind,x
    sta.w second_shot_kind,x
    sta.w third_shot_kind,x
    stz.w object_part_cycle_kept,x
    stz.w object_free_pause,x
    stz.w third_shot_sprites,x
    lda.w #$0008
    sta.w second_shot_sprites,x
    lda.w #$0010
    sta.w object_free_speed_x,x
    stz.w shot_heading,x
    lda.w #$0404
    sta.w second_shot_heading,x
    sta.w third_shot_heading,x
    stz.w second_shot_wait,x
    lda.w object_free_x,x
    sta.w second_shot_x,x
    sta.w third_shot_x,x
    lda.w second_shot_y,x
    sta.w object_free_y,x
    txa
    lsr a
    tay
    lda.w #$0010
    sta.b scratch_a
    lda.w #$CB00
.L3:
    sta.w object_shot_lists,y
    iny
    iny
    dec.b scratch_a
    bne .L3
    sep #$20
    lda.b #$00
    xba
    lda.w object_facing,x
    rep #$20
    beq .L5
    bmi .L4
    dec a
    beq .L6
    lda.w object_free_x,x
    clc
    adc.w #$000C
    sta.w second_shot_x,x
    clc
    adc.w #$0012
    sta.w third_shot_x,x
    bra .L7
.L4:
    lda.w object_free_x,x
    sec
    sbc.w #$000C
    sta.w second_shot_x,x
    sec
    sbc.w #$0012
    sta.w third_shot_x,x
    bra .L7
.L5:
    lda.w object_free_y,x
    sec
    sbc.w #$000C
    sta.w second_shot_y,x
    sec
    sbc.w #$0012
    sta.w third_shot_y,x
    bra .L7
.L6:
    lda.w object_free_y,x
    clc
    adc.w #$000C
    sta.w second_shot_y,x
    clc
    adc.w #$0012
    sta.w third_shot_y,x
.L7:
    sec
    rts

; @routine C1:8B26 MagicTrailTurn
; WHAT IT DOES: One frame of a trailing spell: its three points turn on, and a new one is set twice in a
; script.
; HOW: Each has an angle of 64 steps at $0C of its part, turned by a step that is handed from place
; to place, $E113, $E122, $E123, $E132, $E133, so that all do the same one after the other. Nothing happens
; while the first step is 0. $E124 counts down; at 2 and at 0 MagicTrailPoint is called.
; WAITS: no.
; Entry: the caster's record, y. Exit: junk in a, y as it is left.
    %at($C18B26, $C18B26)
MagicTrailTurn:
    rep #$20
    lda.w shot_speed,x
    and.w #$007F
    bne .L1
    rts
.L1:
    clc
    adc.w object_free_speed_x,x
    and.w #$003F
    sta.w object_free_speed_x,x
    lda.w second_shot_sprites,x
    clc
    adc.w second_shot_speed,x
    and.w #$003F
    sta.w second_shot_sprites,x
    lda.w third_shot_sprites,x
    clc
    adc.w third_shot_speed,x
    and.w #$003F
    sta.w third_shot_sprites,x
    sep #$20
    lda.w third_shot_heading,x
    sta.w third_shot_speed,x
    lda.w second_shot_speed,x
    sta.w third_shot_heading,x
    lda.w second_shot_heading,x
    sta.w second_shot_speed,x
    lda.w shot_speed,x
    sta.w second_shot_heading,x
    lda.w second_shot_wait,x
    beq .L2
    dec a
    sta.w second_shot_wait,x
    beq .L3
    cmp.b #$02
    beq .L3
.L2:
    rts
.L3:
    brl MagicTrailPoint

; @routine C1:8DC5 MagicShotsFly
; WHAT IT DOES: One frame of the flight of a spell's three shots.
; HOW: MagicShotFly for each. A trail (kind 4) is moved with its script instead.
; WAITS: no.
; Entry: the caster's record, y. Exit: y as it is left.
    %at($C18DC5, $C18DC5)
MagicShotsFly:
    sep #$20
    lda.w shot_kind,x
    cmp.b #$04
    bne .L1
    rts
.L1:
    ldy.w #$0000
    jsr.w MagicShotFly
    ldy.w #$0010
    jsr.w MagicShotFly
    ldy.w #$0020

; @routine C1:8DDE MagicShotFly
; WHAT IT DOES: One frame of the flight of one shot.
; HOW: It waits for its time, then gains 2 in speed each frame up to its top speed. If its target is out
; of play it is gone. MagicShotSteer gets heading, speed and place in $02 to $06 and hands the
; movement back there. When the target is reached the spell lands and the shot is gone, or it flies on to
; the one the spell is thrown at.
; WAITS: no.
; Entry: the caster's record, the shot's offset in it. Exit: the shot's place, the two together.
    %at($C18DDE, $C18DDE)
MagicShotFly:
    sty.b scratch_a
    rep #$20
    txa
    ora.b scratch_a
    tay
    sep #$20
    lda.w shot_kind,y
    beq .L1
    lda.w object_held_motion,y
    beq .L2
    dec a
    sta.w object_held_motion,y
.L1:
    rts
.L2:
    lda.w shot_speed,y
    cmp.w object_chain_next,y
    bcs .L3
    inc a
    inc a
    sta.w shot_speed,y
.L3:
    phy
    lda.w object_chain_left,y
    xba
    lda.b #$00
    tay
    lda.w object_state,y
    beq .L4
    bpl .L5
.L4:
    lda.b #$00
    ply
    sta.w shot_kind,y
    rts
.L5:
    ply
    rep #$20
    lda.w shot_heading,y
    sta.b scratch_c
    lda.w object_free_speed_x,y
    and.w #$0F0F
    sta.b scratch_m
    lda.w object_free_x,y
    clc
    adc.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_screen_y,x
    clc
    adc.w object_free_y,y
    sta.b scratch_g
    lda.w object_chain_shown,y
    phy
    tay
    jsr.w MagicShotSteer
    ply
    bcc .L6
    rep #$20
    lda.b scratch_c
    sta.w shot_heading,y
    lda.b scratch_m
    sta.w object_free_speed_x,y
    lda.b scratch_e
    clc
    adc.w object_free_x,y
    sta.w object_free_x,y
    lda.b scratch_g
    clc
    adc.w object_free_y,y
    sta.w object_free_y,y
    rts
.L6:
    rep #$20
    lda.w object_chain_shown,y
    phy
    phx
    tay
    jsr.w MagicSpellLand
    bcs .L7
    plx
    ply
    sep #$20
    lda.b #$00
    sta.w shot_kind,y
    rts
.L7:
    plx
    ply
    rep #$20
    sta.w object_chain_shown,y
    rts

; @routine C1:8E93 MagicShotSteer
; WHAT IT DOES: Turns a shot towards its target and works out how far it goes in this frame.
; HOW: The distances across and down are brought to the first eighth of the circle; $00 keeps the
; quarter and $01 in bit 7 that the two were exchanged. Sixteen times the shorter one by the longer one
; is the place in the table of angles at $C1:9006. Below speed $20 a shot flies straight on. It takes the
; target's heading when it is at most 4 steps of 256 off to one side or 5 to the other, else turns by 3
; to 7 steps, more the nearer the target is. Speed times cosine and sine give the way in eighths of a
; dot; what is over is kept in $0C and $0D. Only the low byte of the longer distance is looked at: at
; 256 to 279 dots a shot counts as there, too.
; WAITS: no.
; Entry: the target's record; heading at $02, speed at $03, place at $04 and $06, rests at $0C and $0D.
; Exit: false when both distances are under 24; else true with the heading at $02, the way at $04 and $06.
    %at($C18E93, $C18E93)
MagicShotSteer:
    sep #$20
    rep #$20
    lda.w object_height,y
    and.w #$007F
    clc
    adc.w object_lift,y
    eor.w #$FFFF
    sec
    adc.w object_screen_y,y
    sec
    sbc.b scratch_g
    sta.b scratch_i
    lda.w object_screen_x,y
    sec
    sbc.b scratch_e
    sta.b scratch_k
    bpl .L2
    eor.w #$FFFF
    inc a
    sta.b scratch_k
    lda.b scratch_i
    bmi .L1
    lda.w #$0040
    bra .L3
.L1:
    eor.w #$FFFF
    inc a
    sta.b scratch_i
    lda.w #$0080
    bra .L5
.L2:
    lda.b scratch_i
    bpl .L4
    eor.w #$FFFF
    inc a
    sta.b scratch_i
    lda.w #$00C0
.L3:
    pha
    lda.b scratch_k
    pha
    lda.b scratch_i
    sta.b scratch_k
    pla
    sta.b scratch_i
    pla
    bra .L5
.L4:
    lda.w #$0000
.L5:
    sta.b scratch_a
    lda.b scratch_i
    cmp.b scratch_k
    bcc .L6
    pha
    lda.b scratch_k
    sta.b scratch_i
    pla
    sta.b scratch_k
    lda.w #$8000
    tsb.b scratch_a
    lda.b scratch_i
.L6:
    asl a
    asl a
    asl a
    asl a
    sta.l WRDIVL
    sep #$20
    lda.b scratch_k
    cmp.b #$18
    bcs .L7
    clc
    rts
.L7:
    sta.l WRDIVB
    eor.b #$FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$03
    bcs .L8
    lda.b #$03
.L8:
    sta.b scratch_k
    lda.b #$00
    xba
    lda.l RDDIVL
    cmp.b #$11
    bcc .L9
    lda.b #$10
.L9:
    phx
    tax
    lda.b scratch_d
    cmp.b #$20
    bcc .L14
    lda.l mirror(slope_angles,1),x
    bit.b scratch_b
    bpl .L10
    eor.b #$3F
.L10:
    ora.b scratch_a
    sec
    sbc.b scratch_c
    beq .L14
    bpl .L11
    cmp.b #$FB
    bcs .L12
    lda.b scratch_c
    sec
    sbc.b scratch_k
    sta.b scratch_c
    bra .L14
.L11:
    cmp.b #$05
    bcc .L13
    lda.b scratch_k
.L12:
    clc
.L13:
    adc.b scratch_c
    sta.b scratch_c
.L14:
    lda.b scratch_d
    sta.l WRMPYA
    rep #$20
    lda.b scratch_c
    and.w #$003F
    asl a
    asl a
    asl a
    tax
    phy
    eor.w #$01FE
    inc a
    inc a
    tay
    bit.b scratch_b
    bvc .L15
    phy
    phx
    ply
    plx
.L15:
    lda.l bank0(quarter_sine),x
    lsr a
    sta.b scratch_k
    tyx
    lda.l bank0(quarter_sine),x
    lsr a
    ply
    plx
    sep #$20
    sta.l WRMPYB
    lda.b #$00
    xba
    bit.b scratch_c
    bpl .L16
    bvs .L18
    bvc .L17
.L16:
    bvc .L18
.L17:
    lda.l RDMPYH
    clc
    adc.b scratch_m
    sta.b scratch_m
    lsr a
    lsr a
    lsr a
    rep #$20
    eor.w #$FFFF
    inc a
    bra .L19
.L18:
    lda.l RDMPYH
    clc
    adc.b scratch_m
    sta.b scratch_m
    lsr a
    lsr a
    lsr a
    rep #$20
.L19:
    sta.b scratch_e
    sep #$20
    lda.b scratch_k
    sta.l WRMPYB
    lda.b #$00
    xba
    bit.b scratch_c
    bpl .L20
    lda.l RDMPYH
    clc
    adc.b scratch_n
    sta.b scratch_n
    lsr a
    lsr a
    lsr a
    rep #$20
    eor.w #$FFFF
    inc a
    bra .L21
.L20:
    lda.l RDMPYH
    clc
    adc.b scratch_n
    sta.b scratch_n
    lsr a
    lsr a
    lsr a
    rep #$20
.L21:
    sta.b scratch_g
    sec
    rts
