; Test menu: replaces SMB1's reset code. Apply at $8000, then Reset.
; Zero page use: $00/$01 text pointer, $02 pad now, $03 pad before, $04 new presses,
;   $05 screen (0 menu,1 buttons,2 color,3 sound), $06 cursor, $07 color, $08 note, $09 redraw flag
; Pad bits: A=$01 B=$02 Select=$04 Start=$08 Up=$10 Down=$20 Left=$40 Right=$80

    SEI
    CLD
    LDX #$FF
    TXS
    LDA #$40
    STA $4017           ; no APU frame IRQ
    LDA #$00
    STA $4015           ; sound channels off
    STA $2000           ; NMI off (everything below polls)
    STA $2001           ; rendering off
    STA $02
    STA $03
    STA $04
    STA $05
    STA $06
    STA $08
    LDA #$0F
    STA $07             ; start with a black background
    LDA #1
    STA $09             ; draw the menu on the first frame

    BIT $2002
w1: BIT $2002
    BPL w1
w2: BIT $2002
    BPL w2

    BIT $2002           ; background palette 0
    LDA #$3F
    STA $2006
    LDA #$00
    STA $2006
    LDX #0
pl: LDA pal,X
    STA $2007
    INX
    CPX #4
    BNE pl

; ---------------- one pass per frame ----------------
frame:
    JSR vbl
    LDA $09
    BEQ nodraw
    JSR fulldraw        ; a screen change: redraw everything
    LDA #0
    STA $09
    JMP logic
nodraw:                 ; otherwise only touch what changes (fits in vblank)
    LDA $05
    BNE n1
    JSR dcur
    JMP nd9
n1: CMP #1
    BNE n2
    JSR dbtn
    JMP nd9
n2: CMP #2
    BNE n3
    JSR dcol
    JMP nd9
n3: JSR dsnd
nd9:
    LDA #0
    STA $2005
    STA $2005
    LDA #$10
    STA $2000

logic:
    JSR rdpad
    LDA $03
    EOR #$FF
    AND $02
    STA $04             ; buttons that went down this frame
    LDA $02
    STA $03
    LDA $05
    BNE l1
    JMP lmain
l1: LDA $02
    AND #$0C
    CMP #$0C            ; Select + Start held: back to the menu
    BNE l2
    LDA #0
    STA $05
    STA $4015
    LDA #1
    STA $09
    JMP frame
l2: LDA $05
    CMP #2
    BNE l3
    JMP lcol
l3: CMP #3
    BNE l4
    JMP lsnd
l4: JMP frame

; ---------------- menu logic ----------------
lmain:
    LDA $04
    AND #$20            ; Down
    BEQ m1
    INC $06
    LDA $06
    CMP #3
    BNE m1
    LDA #0
    STA $06
m1: LDA $04
    AND #$10            ; Up
    BEQ m2
    DEC $06
    BPL m2
    LDA #2
    STA $06
m2: LDA $04
    AND #$01            ; A enters the test
    BEQ m3
    LDA $06
    CLC
    ADC #1
    STA $05
    LDA #1
    STA $09
m3: JMP frame

; ---------------- color test logic ----------------
lcol:
    LDA $04
    AND #$40            ; Left
    BEQ c1
    DEC $07
c1: LDA $04
    AND #$80            ; Right
    BEQ c2
    INC $07
c2: LDA $07
    AND #$3F
    STA $07
    JMP frame

; ---------------- sound test logic ----------------
lsnd:
    LDA $04
    AND #$40            ; Left
    BEQ s1
    DEC $08
s1: LDA $04
    AND #$80            ; Right
    BEQ s2
    INC $08
s2: LDA $08
    AND #7
    STA $08
    LDA $04
    AND #$01            ; A plays the note on pulse 1
    BEQ s3
    LDA #1
    STA $4015
    LDA #$BF            ; duty 50%, hold, constant volume 15
    STA $4000
    LDX $08
    LDA plo,X
    STA $4002
    LDA phi,X
    STA $4003
s3: LDA $04
    AND #$02            ; B stops it
    BEQ s4
    LDA #0
    STA $4015
s4: JMP frame

; ---------------- subroutines ----------------
vbl:
    BIT $2002
    BPL vbl
    RTS

rdpad:
    LDA #1
    STA $4016
    LDA #0
    STA $4016
    LDX #8
rp: LDA $4016
    LSR A
    ROR $02
    DEX
    BNE rp
    RTS

fulldraw:
    LDA #0
    STA $2001           ; rendering off while we redraw
    BIT $2002
    JSR clrnt
    LDA $05
    ASL A
    TAX
    LDA lists,X
    STA $00
    LDA lists+1,X
    STA $01
    JSR dl
    JSR vbl
    LDA #0
    STA $2005
    STA $2005
    LDA #$10
    STA $2000
    LDA #$0A
    STA $2001
    RTS

clrnt:                  ; nametable 0: 960 blank tiles, then 64 attribute bytes of 0
    LDA #$20
    STA $2006
    LDA #$00
    STA $2006
    LDA #$24
    LDX #3
    LDY #0
q1: STA $2007
    INY
    BNE q1
    DEX
    BNE q1
    LDY #192
q2: STA $2007
    DEY
    BNE q2
    LDA #$00
    LDY #64
q3: STA $2007
    DEY
    BNE q3
    RTS

dl:                     ; draw list at ($00): hi, lo, count, tiles ... ends with hi = 0
    LDY #0
d1: LDA ($00),Y
    BEQ d9
    STA $2006
    INY
    LDA ($00),Y
    STA $2006
    INY
    LDA ($00),Y
    TAX
    INY
d2: LDA ($00),Y
    STA $2007
    INY
    DEX
    BNE d2
    JMP d1
d9: RTS

dcur:                   ; menu cursor: a dash next to the selected line
    LDX #0
k1: LDA #$21
    STA $2006
    LDA curlo,X
    STA $2006
    LDA #$24
    CPX $06
    BNE k2
    LDA #$28
k2: STA $2007
    INX
    CPX #3
    BNE k1
    RTS

dbtn:                   ; one tile per button: its letter while held, a dash otherwise
    LDA #$21
    STA $2006
    LDA #$8C
    STA $2006
    LDX #0
b1: LDA $02
    AND mask,X
    BEQ b2
    LDA letters,X
    JMP b3
b2: LDA #$28
b3: STA $2007
    INX
    CPX #8
    BNE b1
    RTS

dcol:                   ; the color number in hex, and put it in the palette
    LDA #$21
    STA $2006
    LDA #$91
    STA $2006
    LDA $07
    LSR A
    LSR A
    LSR A
    LSR A
    STA $2007
    LDA $07
    AND #$0F
    STA $2007
    LDA #$3F
    STA $2006
    LDA #$00
    STA $2006
    LDA $07
    STA $2007
    RTS

dsnd:                   ; note name
    LDA #$21
    STA $2006
    LDA #$90
    STA $2006
    LDX $08
    LDA names,X
    STA $2007
    RTS

; ---------------- data ----------------
pal:     .byte $0F,$30,$30,$30
curlo:   .byte $4A,$8A,$CA
mask:    .byte $01,$02,$04,$08,$10,$20,$40,$80
letters: .byte $0A,$0B,$1C,$1D,$1E,$0D,$15,$1B       ; A B S T U D L R
names:   .byte $0C,$0D,$0E,$0F,$10,$0A,$0B,$0C       ; C D E F G A B C
plo:     .byte $AC,$7C,$53,$40,$1D,$FD,$E2,$D5       ; pulse periods, C4 to C5
phi:     .byte $01,$01,$01,$01,$01,$00,$00,$00
lists:   .word lst0,lst1,lst2,lst3

lst0:
    .byte $20,$C9,13   ; SELECT A TEST
    .byte $1C,$0E,$15,$0E,$0C,$1D,$24,$0A,$24,$1D,$0E,$1C,$1D
    .byte $21,$4C,11   ; BUTTON TEST
    .byte $0B,$1E,$1D,$1D,$18,$17,$24,$1D,$0E,$1C,$1D
    .byte $21,$8C,10   ; COLOR TEST
    .byte $0C,$18,$15,$18,$1B,$24,$1D,$0E,$1C,$1D
    .byte $21,$CC,10   ; SOUND TEST
    .byte $1C,$18,$1E,$17,$0D,$24,$1D,$0E,$1C,$1D
    .byte $22,$CB,10   ; A TO ENTER
    .byte $0A,$24,$1D,$18,$24,$0E,$17,$1D,$0E,$1B
    .byte $00
lst1:
    .byte $20,$CA,11   ; BUTTON TEST
    .byte $0B,$1E,$1D,$1D,$18,$17,$24,$1D,$0E,$1C,$1D
    .byte $21,$C8,16   ; S-SELECT T-START
    .byte $1C,$28,$1C,$0E,$15,$0E,$0C,$1D,$24,$1D,$28,$1C,$1D,$0A,$1B,$1D
    .byte $22,$C4,24   ; SELECT AND START TO EXIT
    .byte $1C,$0E,$15,$0E,$0C,$1D,$24,$0A,$17,$0D,$24,$1C,$1D,$0A,$1B,$1D,$24,$1D,$18,$24,$0E,$21,$12,$1D
    .byte $00
lst2:
    .byte $20,$CB,10   ; COLOR TEST
    .byte $0C,$18,$15,$18,$1B,$24,$1D,$0E,$1C,$1D
    .byte $21,$8B,6   ; COLOR 
    .byte $0C,$18,$15,$18,$1B,$24
    .byte $22,$84,24   ; LEFT AND RIGHT TO CHANGE
    .byte $15,$0E,$0F,$1D,$24,$0A,$17,$0D,$24,$1B,$12,$10,$11,$1D,$24,$1D,$18,$24,$0C,$11,$0A,$17,$10,$0E
    .byte $22,$C4,24   ; SELECT AND START TO EXIT
    .byte $1C,$0E,$15,$0E,$0C,$1D,$24,$0A,$17,$0D,$24,$1C,$1D,$0A,$1B,$1D,$24,$1D,$18,$24,$0E,$21,$12,$1D
    .byte $00
lst3:
    .byte $20,$CB,10   ; SOUND TEST
    .byte $1C,$18,$1E,$17,$0D,$24,$1D,$0E,$1C,$1D
    .byte $21,$8B,5   ; NOTE 
    .byte $17,$18,$1D,$0E,$24
    .byte $22,$09,14   ; A PLAY  B STOP
    .byte $0A,$24,$19,$15,$0A,$22,$24,$24,$0B,$24,$1C,$1D,$18,$19
    .byte $22,$84,24   ; LEFT AND RIGHT TO CHANGE
    .byte $15,$0E,$0F,$1D,$24,$0A,$17,$0D,$24,$1B,$12,$10,$11,$1D,$24,$1D,$18,$24,$0C,$11,$0A,$17,$10,$0E
    .byte $22,$C4,24   ; SELECT AND START TO EXIT
    .byte $1C,$0E,$15,$0E,$0C,$1D,$24,$0A,$17,$0D,$24,$1C,$1D,$0A,$1B,$1D,$24,$1D,$18,$24,$0E,$21,$12,$1D
    .byte $00
