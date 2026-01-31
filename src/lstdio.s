#define CR_CRLF         1       // Convert \n to \r\n (+10 bytes)
#define USE_XPRINTF     1       // Enable xprintf function (+194 bytes)
#define USE_XSPRINTF    1       // Add xsprintf function (+78 bytes)
#define USE_XFPRINTF    0       // Add xfprintf function (+54 bytes)
#define USE_XATOI       1       // Enable xatoi function (+182 bytes)


.nolist
#include <avr/io.h>     // Include device specific definitions.
.list


; чтение из flash памяти (24-х разрядная адресация) с инкрементом счетчика адреса
; на входе:
;    Z       - младшие 16 бит адреса (0..15)
;    hr      - регистр со старшими битами адреса (16..23)
;              по дефолту подставляется r14
;    reg     - регистр куда считаем значение
.macro _ELPMI   reg, hr=r14
        out     _SFR_IO_ADDR(RAMPZ), \hr
        elpm    \reg, Z
        ; инкрементируем адрес
        sec
        adc     ZL, r1         ; lo addr (0-7 bits)
        adc     ZH, r1         ; med addr (8-15 bits)
        adc     \hr, r1        ; hi addr (16-23 bits)
.endm





.section .bss
.global lfunc_out       ; xfunc_out must be initialized before using this module.
lfunc_out:      .ds.w   1



.section .text


; вывод символа во внешнюю функцию в [lfunc_out]
; на входе:
;   r24 - выводимый символ
;
.func lxputc
.global lxputc
lxputc:
#if CR_CRLF
        cpi     r24, 10         ;LF --> CRLF
        brne    1f              ;
        ldi     r24, 13         ;
        rcall   1f              ;
        ldi     r24, 10         ;
1:
#endif
        push    ZH
        push    ZL
        lds     ZL, lfunc_out+0 ;Pointer to the registered output function.
        lds     ZH, lfunc_out+1 ;
        sbiw    ZL, 0           ;Skip if null
        breq    2f              ;
        icall
2:      pop     ZL
        pop     ZH
        ret
.endfunc



;---------------------------------------------------------------------------
; Direct ROM string output
;
; Prototype: void xputs (uint_farptr_t str); // rom string to be output
; note: используется только 24-х битный адрес

.func lxputs
.global lxputs                  ; ptr in r25:r24:r23:r22
lxputs:
        push    r14
        movw    ZL, r22         ; Z - (low 16 bits address)
        mov     r14, r24        ; r14 - (hi byte address)
1:
        _ELPMI   r24
        ; while (*p != 0)
        cpi     r24, 0
        breq    2f
        rcall   lxputc
        rjmp    1b
2:
        pop     r14
        ret
.endfunc


;---------------------------------------------------------------------------
; Extended direct numeral string output (32bit version)
;
;Prototype: void xitoa (long value,     // value to be output
;                       char radix,     // radix
;                       char width);    // minimum width
;

.func lxitoa
.global lxitoa
lxitoa:
                                ;r25:r22 = value, r20 = base, r18 = digits
        clr     r31             ;r31 = stack level
        ldi     r30, ' '        ;r30 = sign
        ldi     r19, ' '        ;r19 = filler
        sbrs    r20, 7          ;When base indicates signd format and the value
        rjmp    0f              ;is minus, add a '-'.
        neg     r20             ;
        sbrs    r25, 7          ;
        rjmp    0f              ;
        ldi     r30, '-'        ;
        com     r22             ;
        com     r23             ;
        com     r24             ;
        com     r25             ;
        adc     r22, r1         ;
        adc     r23, r1         ;
        adc     r24, r1         ;
        adc     r25, r1         ;/
0:      sbrs    r18, 7          ;When digits indicates zero filled,
        rjmp    1f              ;filler is '0'.
        neg     r18             ;
        ldi     r19, '0'        ;/
                                ;----- string conversion loop
1:      ldi     r21, 32         ;r26 = r25:r22 % r20
        clr     r26             ;r25:r22 /= r20
2:      lsl     r22             ;
        rol     r23             ;
        rol     r24             ;
        rol     r25             ;
        rol     r26             ;
        cp      r26, r20        ;
        brcs    3f              ;
        sub     r26, r20        ;
        inc     r22             ;
3:      dec     r21             ;
        brne    2b              ;/
        cpi     r26, 10         ;r26 is a numeral digit '0'-'F'
        brcs    4f              ;
        subi    r26, -7         ;
4:      subi    r26, -'0'       ;/
        push    r26             ;Stack it
        inc     r31             ;/
        cp      r22, r1         ;Repeat until r25:r22 gets zero
        cpc     r23, r1         ;
        cpc     r24, r1         ;
        cpc     r25, r1         ;
        brne    1b              ;/

        cpi     r30, '-'        ;Minus sign if needed
        brne    5f              ;
        push    r30             ;
        inc     r31             ;/
5:      cp      r31, r18        ;Filler
        brcc    6f              ;
        push    r19             ;
        inc     r31             ;
        rjmp    5b              ;/

6:      pop     r24             ;Flush stacked digits and exit
        rcall   lxputc          ;
        dec     r31             ;
        brne    6b              ;/

        ret
.endfunc




; на входе:
;    Y  - адрес параметров на стеке
; задействованы регистры:
;    r14:ZH:ZL - адрес форматной строки
;    r24       - выводимый символ
;    r0,r18-r26
;
.func lxvprintf
lxvprintf:
        push    r14
        ld      ZL, Y+          ; Z = pointer to format string
        ld      ZH, Y+          ;
        ld      r14, Y+         ; r14 - старшие биты адреса форматной строки
        ld      r24, Y+         ; отбрасываем биты 24..31

0:      _ELPMI  r24             ; получаем очередной символ
        cpi     r24, 0
        breq    90f             ; -> уходим
        cpi     r24, '%'
        breq    20f             ; -> похоже на спецсимвол
1:
        rcall   lxputc          ; просто выводим символ
        rjmp    0b              ; и продолжаем сканировать строку
90:
        pop     r14
        ret

20:
        ldi     r18, 0          ; r18: digits
        clt                     ; очищаем флаг T (filler)
        _ELPMI  r21             ; получаем спецсимвол
        cpi     r21, '%'
        breq    1b              ; -> ложная тревога, просто выводим символ '%'
        cpi     r21, '0'        ; символ-заполнитель '0'?
        brne    23f             ;
        set                     ; устанавливаем флаг наличия заполнения нулем
22:
        _ELPMI  r21             ; читаем ширину поля
23:
        cpi     r21, '9'+1      ;
        brcc    24f             ;
        subi    r21, '0'        ;
        brcs    90b             ;
        lsl     r18             ;
        mov     r0, r18         ;
        lsl     r18             ;
        lsl     r18             ;
        add     r18, r0         ;
        add     r18, r21        ;
        rjmp    22b             ;

24:
        brtc    25f             ; get value (low word)
        neg     r18             ;
25:
        ; читаем со стека следующий параметр
        ld      r24, Y+         ;
        ld      r25, Y+         ;/
        ; проверяем тип параметра
        cpi     r21, 'c'
        breq    1b              ; -> это символ, выводим его
        cpi     r21, 's'
        breq    50f             ; -> это строка в RAM
        cpi     r21, 'S'
        breq    60f             ; -> это строка в ROM
        ; это число
        movw    r22, r24
        clr     r24
        clr     r25             ; r25:r22 = value
        clt
        cpi     r21, 'l'
        brne    26f
        ; это длинное целое (32 бит)
        ld      r24, Y+         ; читаем со стека старшую часть
        ld      r25, Y+
        set
        _ELPMI   r21            ; читаем символ-определитель типа параметра
26:     cpi     r21, 'd'        ;Is type signed decimal?
        brne    27f
        ; это знаковое целое
        ldi     r20, -10        ; r20 - база числа = -10
        brts    40f
        sbrs    r23, 7
        rjmp    40f
        ; расширяем знак старших бит
        ldi     r24, -1
        ldi     r25, -1
        rjmp    40f
27:
        cpi     r21, 'u'
        ldi     r20, 10         ; r20 - база числа = 10
        breq    40f             ; -> это беззнаковое целое
        cpi     r21, 'X'
        ldi     r20, 16         ; r20 - база числа = 16
        breq    40f             ; -> это число в шестнадцатеричном виде
        cpi     r21, 'b'
        ldi     r20, 2          ; r20 - база числа = 2
        breq    40f             ; -> это число в бинарном виде
        pop     r14
        ret                     ; что-то незнакомое, уходим
40:
        ; функция вывода длинного целого по базе r20
        push    ZH              ;Output the value
        push    ZL
        rcall   lxitoa
42:     pop     ZL
        pop     ZH
        rjmp    0b

50:     ; вывод строки из RAM
        push    ZH              ;Put a string on the RAM
        push    ZL
        movw    ZL, r24
51:     ld      r24, Z+
        cpi     r24, 0
        breq    42b
        rcall   lxputc
        rjmp    51b

60:     push    ZH              ;Put a string on the ROM
        push    ZL
        movw    r22, r24        ; переносим младший адрес в r23:r22
        ld      r24, Y+         ; и считываем старший
        ld      r25, Y+
        rcall   lxputs
        rjmp    42b
.endfunc


.func lxprintf
.global lxprintf
lxprintf:
        push    YH
        push    YL
        in      YL, _SFR_IO_ADDR(SPL)
#ifdef SPH
        in      YH, _SFR_IO_ADDR(SPH)
#else
        clr     YH
#endif
        adiw    YL, 5           ; Y = pointer to arguments
        rcall   lxvprintf
        pop     YL
        pop     YH
        ret
.endfunc



; old
; на входе:
;   r15:r14 - адрес буфера
;   r24     - символ
;putram:
;        mov     ZL, r14
;        mov     ZH, r15
;        st      Z+, r24
;        mov     r14, ZL
;        mov     r15, ZH
;        ret

; меняем r15:r14 на r13:r12
putram:
        mov     ZL, r12
        mov     ZH, r13
        st      Z+, r24
        mov     r12, ZL
        mov     r13, ZH
        ret



.func lxsprintf
.global lxsprintf
lxsprintf:
        ; save stack
        push    YH
        push    YL
        ; получаем адрес стека в Y
        in      YL, _SFR_IO_ADDR(SPL)
#ifdef SPH
        in      YH, _SFR_IO_ADDR(SPH)
#else
        clr     YH
#endif
        adiw    YL, 5           ;Y = pointer to arguments
        ; сохраняем адрес функции вывода символа
        lds     ZL, lfunc_out+0 ;Save registered output function
        lds     ZH, lfunc_out+1 ;
        push    ZL              ;
        push    ZH              ;/
        ; и подменяем ее на свою
        ldi     ZL, lo8(pm(putram));Set local output function
        ldi     ZH, hi8(pm(putram));
        sts     lfunc_out+0, ZL ;
        sts     lfunc_out+1, ZH ;/
        ; инициализируем указатель на буфер
        push    r13
        push    r12             ;
        ld      r12, Y+         ;
        ld      r13, Y+         ;/
        rcall   lxvprintf
        ; завершаем строку в буфере нулем и восстанавливаем запорченные регистры
        mov     ZL, r12
        mov     ZH, r13
        st      Z, r1
        pop     r12
        pop     r13
        ; восстанавливаем адрес функции вывода символа
        pop     ZH
        pop     ZL
        sts     lfunc_out+0, ZL
        sts     lfunc_out+1, ZH
        ; restore stack
        pop     YL
        pop     YH
        ; и уходим
        ret
.endfunc

