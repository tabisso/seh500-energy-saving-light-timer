.syntax unified
.cpu cortex-m4
.thumb
.text
.p2align 1

/* Byte offsets for the fields in the C LightTimer struct. */
.equ TIMER_START_TICK,    0
.equ TIMER_ON_SINCE,      4
.equ TIMER_TIMEOUT,       8
.equ TIMER_COMPLETED_ON, 12
.equ TIMER_LIGHT_ON,     16

/* Find how many ticks are left in the countdown. */
.global light_timer_remaining
.type light_timer_remaining, %function
.thumb_func
light_timer_remaining:
    /* R0 = current tick, R1 = start tick, R2 = timeout. */
    subs r0, r0, r1
    cmp  r0, r2
    bhs  remaining_zero

    /* Remaining time = timeout - elapsed time. */
    subs r0, r2, r0
    bx   lr

remaining_zero:
    movs r0, #0
    bx   lr
.size light_timer_remaining, . - light_timer_remaining

/* Add the current LED on-time to the previous total. */
.global light_timer_total_on
.type light_timer_total_on, %function
.thumb_func
light_timer_total_on:
    /* R0 = current tick, R1 = LED-on start, R2 = previous total. */
    subs r0, r0, r1
    adds r0, r0, r2
    bx   lr
.size light_timer_total_on, . - light_timer_total_on

/* Start or restart the countdown when SW2 is pressed. */
.global light_timer_start
.type light_timer_start, %function
.thumb_func
light_timer_start:
    /* R0 = timer address, R1 = current tick, R2 = timeout. */
    ldr  r3, [r0, #TIMER_LIGHT_ON]
    cmp  r3, #0
    bne  restart_countdown

    /* The LED was off. Record when this on period begins. */
    str  r1, [r0, #TIMER_ON_SINCE]
    movs r3, #1
    str  r3, [r0, #TIMER_LIGHT_ON]

restart_countdown:
    /* Every press sets a new countdown start and timeout. */
    str  r1, [r0, #TIMER_START_TICK]
    str  r2, [r0, #TIMER_TIMEOUT]
    bx   lr
.size light_timer_start, . - light_timer_start


/* Check whether the LED should turn off. */
.global light_timer_expire
.type light_timer_expire, %function
.thumb_func
light_timer_expire:
    /* R0 = timer address, R1 = current tick. */
    ldr  r2, [r0, #TIMER_LIGHT_ON]
    cmp  r2, #0
    beq  no_shutoff

    /* Elapsed countdown time = current tick - last press tick. */
    ldr  r2, [r0, #TIMER_START_TICK]
    subs r2, r1, r2
    ldr  r3, [r0, #TIMER_TIMEOUT]
    cmp  r2, r3
    blo  no_shutoff

    /* Add the full on period to the previous total. */
    ldr  r2, [r0, #TIMER_ON_SINCE]
    subs r2, r1, r2
    ldr  r3, [r0, #TIMER_COMPLETED_ON]
    adds r3, r3, r2
    str  r3, [r0, #TIMER_COMPLETED_ON]

    /* Mark the light off and return 1 so C turns off the LED. */
    movs r2, #0
    str  r2, [r0, #TIMER_LIGHT_ON]
    movs r0, #1
    bx   lr

no_shutoff:
    movs r0, #0
    bx   lr
.size light_timer_expire, . - light_timer_expire

.global light_timer_parse_timeout
.type light_timer_parse_timeout, %function
.thumb_func
light_timer_parse_timeout:
    /* R0 points to the text after "SET ". R1 holds the number. */
    movs r1, #0
    movs r3, #10

read_digit:
    ldrb r2, [r0]
    cmp  r2, #0
    beq  check_timeout

    /* Check that the character is a digit. */
    cmp  r2, #48             /* ASCII '0' */
    blo  invalid_timeout
    cmp  r2, #57             /* ASCII '9' */
    bhi  invalid_timeout
    subs r2, r2, #48         /* Convert ASCII to a number. */

    /* New value = old value * 10 + digit. */
    muls r1, r3, r1
    adds r1, r1, r2
    cmp  r1, #60
    bhi  invalid_timeout

    adds r0, r0, #1          /* Move to the next character. */
    b    read_digit

check_timeout:
    cmp  r1, #0
    beq  invalid_timeout
    mov  r0, r1              /* Return the valid timeout. */
    bx   lr

invalid_timeout:
    movs r0, #0
    bx   lr
.size light_timer_parse_timeout, . - light_timer_parse_timeout
