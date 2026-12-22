; A boss that changes its colours: its choice of moves and attacks, and the changes.

if !JP == 0
; @routine C2:42E1 EnemyRecolourStartMarked
; WHAT IT DOES: The start of the boss in the US version, which marks its record first.
; HOW: The record's $A2 is set to $C7, then the start proper. The Japanese version begins with that.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C242E1, $C242E1)
EnemyRecolourStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:42E4 EnemyRecolourStart
; WHAT IT DOES: Start of the boss: first mode.
; HOW: $7E of the record becomes 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C242E4, $C2430A)
EnemyRecolourStart:
    stz.w actor_mode,x
    rts

; @routine C2:42E8 EnemyRecolourChooseMove
; WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction.
; HOW: Two steps or more away: one table by direction. Nearer: one of two tables, by a chance of one in three
; and two in three.
; WAITS: no.
; Entry: nothing. Exit: the address of the move's script.
    %at($C242E8, $C2430E)
EnemyRecolourChooseMove:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0002
    bcs .L1
    lda.w #$0002
    jsr.w ActorRandom
    ldx.b actor_now
    and.w #$00FF
    beq .L2
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l recolour_moves_near,x
    rts
.L1:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l recolour_moves_far,x
    rts
.L2:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l recolour_moves_near_rare,x
    rts

; @routine C2:4330 EnemyRecolourHalfGone
; WHAT IT DOES: Changes the boss to its second mode once half its hit points are gone.
; HOW: Half of $0184 is compared with $0182; $7E becomes 8.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when it changed.
    %at($C24330, $C24356)
EnemyRecolourHalfGone:
    lda.w actor_hit_points_full,x
    lsr a
    cmp.w actor_hit_points,x
    bcc .L1
    lda.w #$0008
    sta.w actor_mode,x
    sec
.L1:
    rts

; @routine C2:4341 EnemyRecolourChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: The change to the second mode has a script of its own for each variant. Else the variant and the mode
; pick a row of four words, kept in $0358. Right at a character half the time one of two scripts of the
; variant; otherwise, and at one step, one of two tables by direction. Farther off, when he stands in line, a
; third table, where 0 means no script. If nothing came of that, one time in 17 it still attacks, with one of
; two scripts by chance.
; WAITS: no.
; Entry: self, the actor's record. Exit: false and the script's address, or true for no attack.
    %at($C24341, $C24367)
EnemyRecolourChooseAttack:
    lda.w actor_mode,x
    bne .L1
    jsr.w EnemyRecolourHalfGone
    bcc .L1
    lda.w actor_variant,x
    asl a
    tax
    lda.l recolour_mode_scripts,x
    clc
    rts
.L1:
    lda.w actor_variant,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w actor_mode,x
    sta.w boss_own_word_1
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection4
    sta.w actor_hero_direction,x
    lda.w actor_nearest_hero,x
    jsr.w ActorNearnessOfHero
    cmp.w #$0001
    bcs .L2
    lda.w #$0001
    jsr.w ActorRandom
    bne .L2
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    sta.b setup_progress
    ldx.b actor_now
    lda.w actor_variant,x
    asl a
    asl a
    clc
    adc.b setup_progress
    tax
    lda.l recolour_attacks_close,x
    clc
    rts
.L2:
    cmp.w #$0002
    bcs .L4
    lda.w #$0001
    jsr.w ActorRandom
    beq .L3
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    clc
    adc.w boss_own_word_1
    tax
    lda.l recolour_attacks_near_a,x
    clc
    rts
.L3:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    clc
    adc.w boss_own_word_1
    tax
    lda.l recolour_attacks_near_b,x
    clc
    rts
.L4:
    lda.w actor_nearest_hero,x
    jsr.w ActorIsOffHeroLines
    bcs .L5
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    clc
    adc.w boss_own_word_1
    tax
    lda.l recolour_attacks_in_line,x
    beq .L5
    clc
    rts
.L5:
    lda.w #$0010
    jsr.w ActorRandom
    bne .L8
    lda.w #$0002
    jsr.w ActorRandom
    bne .L6
    lda.w #ver($D6A3,$D6C7)
    clc
    rts
.L6:
    ldx.b actor_now
    lda.w actor_variant,x
    bne .L7
    lda.w #ver($D6A5,$D6C9)
    clc
    rts
.L7:
    lda.w #ver($D6C8,$D6EC)
    clc
    rts
.L8:
    sec
    rts

; @routine C2:4412 EnemyRecolourNothing
; WHAT IT DOES: Nothing: the boss has no doings of its own at its end.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24412, $C24438)
EnemyRecolourNothing:
    rts

; @routine C2:4413 EnemyRecolourNearEnough
; WHAT IT DOES: Tells the script whether the second variant may stop waiting for a character.
; HOW: The first variant never waits. The second waits at least 24 frames and at most 60; between them it
; goes on when the nearest character is less than five steps of 16 away.
; WAITS: no.
; Entry: self, the actor's record. Exit: true to go on.
    %at($C24413, $C24439)
EnemyRecolourNearEnough:
    lda.w actor_variant,x
    beq .L1
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L2
    cmp.w #$003C
    bcs .L1
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0005
    bcs .L2
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C2:4437 EnemyRecolourChange
; WHAT IT DOES: Fades the second variant to its other colours.
; HOW: Rows 13 and 14 go to palettes $1C and $1D in 16 steps, and the numbers are noted. The first variant
; has no other colours.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C24437, $C2445D)
EnemyRecolourChange:
    lda.w actor_variant,x
    beq .L1
    sep #$20
    ldx.w #$000D
    lda.b #$1C
    sta.w colour_row_palettes,x
    inx
    lda.b #$1D
    sta.w colour_row_palettes,x
    rep #$20
    ldx.w #$001C
    ldy.w #$000D
    lda.w #$0010
    jsr.w EffectFadeStart
    ldx.w #$001D
    ldy.w #$000E
    lda.w #$0010
    jsr.w EffectFadeStart
.L1:
    rts

; @routine C2:4467 EnemyRecolourChangeDone
; WHAT IT DOES: Tells the script whether the change of colours has had its time.
; HOW: 16 frames for the second variant, none for the first.
; WAITS: no.
; Entry: self, the actor's record. Exit: true to go on.
    %at($C24467, $C2448D)
EnemyRecolourChangeDone:
    lda.w actor_variant,x
    beq .L1
    lda.w actor_frames,x
    cmp.w #$0010
    bcs .L1
    rts
.L1:
    sec
    rts

; @routine C2:4477 EnemyRecolourChangeBack
; WHAT IT DOES: Fades the boss to another two palettes in 22 steps.
; HOW: Rows 13 and 14 are noted as palettes $1E and $1F, but both fade to $1E; the second should have been
; $1F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24477, $C2449D)
EnemyRecolourChangeBack:
    sep #$20
    ldx.w #$000D
    lda.b #$1E
    sta.w colour_row_palettes,x
    inx
    lda.b #$1F
    sta.w colour_row_palettes,x
    rep #$20
    ldx.w #$001E
    ldy.w #$000D
    lda.w #$0016
    jsr.w EffectFadeStart
    ldx.w #$001E
    ldy.w #$000E
    lda.w #$0016
    jsr.w EffectFadeStart
    rts

; @routine C2:44A2 EnemyRecolourGlide
; WHAT IT DOES: Movement each frame: goes on at its speed and turns back at walls.
; HOW: The common movement with the word that is always 0, which means turning back.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C244A2, $C244C8)
EnemyRecolourGlide:
    lda.b word_zero
    jsr.w ActorMoveChoosing
    rts
