
/*
 * ClimateLogic.S
 *
 * Educational Climate Status Simulator
 * FRDM-K64F / ARM Cortex-M4
 *
 * GNU Thumb Assembly functional logic module.
 *
 * Status values:
 *   0 = NORMAL
 *   1 = WARNING
 *   2 = CRITICAL
 *
 * Command parser return values:
 *   0 = status
 *   1 = set normal
 *   2 = set warning
 *   3 = set critical
 * 255 = invalid command
 *
 * LED mask:
 *   Bit 0 = Red
 *   Bit 1 = Green
 *   Bit 2 = Blue
 */

.syntax unified
.cpu cortex-m4
.thumb

.section .text
.align 2

.global ASM_GetNextStatus
.global ASM_GetBlinkInterval
.global ASM_IsValidStatus
.global ASM_GetLedMask
.global ASM_ShouldToggleBlink
.global ASM_UpdateChangeCount
.global ASM_ParseCommand

/* ============================================================
 * FUNCTION 1: Calculate the next climate status
 *
 * Input:  R0 = current status
 * Output: R0 = next status
 *
 * NORMAL -> WARNING
 * WARNING -> CRITICAL
 * CRITICAL -> NORMAL
 * ============================================================ */

.type ASM_GetNextStatus, %function
.thumb_func

ASM_GetNextStatus:
    CMP R0, #2
    BHS next_status_normal
    ADDS R0, R0, #1
    BX LR

next_status_normal:
    MOVS R0, #0
    BX LR

.size ASM_GetNextStatus, .-ASM_GetNextStatus


/* ============================================================
 * FUNCTION 2: Get the LED blinking interval
 *
 * Input:  R0 = climate status
 * Output: R0 = interval in milliseconds
 *
 * NORMAL   = 0 ms
 * WARNING  = 500 ms
 * CRITICAL = 250 ms
 * ============================================================ */

.type ASM_GetBlinkInterval, %function
.thumb_func

ASM_GetBlinkInterval:
    CMP R0, #1
    BEQ warning_interval

    CMP R0, #2
    BEQ critical_interval

    MOVS R0, #0
    BX LR

warning_interval:
    MOVW R0, #500
    BX LR

critical_interval:
    MOVS R0, #250
    BX LR

.size ASM_GetBlinkInterval, .-ASM_GetBlinkInterval


/* ============================================================
 * FUNCTION 3: Validate a climate status
 *
 * Input:  R0 = climate status
 * Output: R0 = 1 if valid, 0 if invalid
 *
 * Valid values: 0, 1, 2
 * ============================================================ */

.type ASM_IsValidStatus, %function
.thumb_func

ASM_IsValidStatus:
    CMP R0, #2
    BHI invalid_status

    MOVS R0, #1
    BX LR

invalid_status:
    MOVS R0, #0
    BX LR

.size ASM_IsValidStatus, .-ASM_IsValidStatus


/* ============================================================
 * FUNCTION 4: Calculate the RGB LED output mask
 *
 * Input:
 *   R0 = climate status
 *   R1 = LED blink state (1 = ON, 0 = OFF)
 *
 * Output:
 *   R0 = LED bit mask
 *
 * Bit 0 = Red
 * Bit 1 = Green
 * Bit 2 = Blue
 *
 * NORMAL   = Green steady
 * WARNING  = Red + Green blinking (Yellow)
 * CRITICAL = Red blinking
 * ============================================================ */

.type ASM_GetLedMask, %function
.thumb_func

ASM_GetLedMask:
    CMP R0, #0
    BEQ led_normal

    CMP R0, #1
    BEQ led_warning

    CMP R0, #2
    BEQ led_critical

    MOVS R0, #0
    BX LR

led_normal:
    MOVS R0, #2
    BX LR

led_warning:
    CMP R1, #0
    BEQ led_off

    MOVS R0, #3
    BX LR

led_critical:
    CMP R1, #0
    BEQ led_off

    MOVS R0, #1
    BX LR

led_off:
    MOVS R0, #0
    BX LR

.size ASM_GetLedMask, .-ASM_GetLedMask


/* ============================================================
 * FUNCTION 5: Determine whether the LED blink interval passed
 *
 * Input:
 *   R0 = current time in milliseconds
 *   R1 = previous blink time
 *   R2 = blink interval
 *
 * Output:
 *   R0 = 1 if interval passed
 *   R0 = 0 if interval has not passed
 *
 * Unsigned subtraction also handles timer wraparound.
 * ============================================================ */

.type ASM_ShouldToggleBlink, %function
.thumb_func

ASM_ShouldToggleBlink:
    SUBS R0, R0, R1
    CMP R0, R2
    BHS blink_interval_passed

    MOVS R0, #0
    BX LR

blink_interval_passed:
    MOVS R0, #1
    BX LR

.size ASM_ShouldToggleBlink, .-ASM_ShouldToggleBlink


/* ============================================================
 * FUNCTION 6: Update the status-change counter
 *
 * Input:
 *   R0 = old status
 *   R1 = new status
 *   R2 = current change count
 *
 * Output:
 *   R0 = updated change count
 *
 * The counter increases only when the status changes.
 * ============================================================ */

.type ASM_UpdateChangeCount, %function
.thumb_func

ASM_UpdateChangeCount:
    CMP R0, R1
    BEQ count_unchanged

    ADDS R2, R2, #1
    MOV R0, R2
    BX LR

count_unchanged:
    MOV R0, R2
    BX LR

.size ASM_UpdateChangeCount, .-ASM_UpdateChangeCount


/* ============================================================
 * FUNCTION 7: Parse serial commands
 *
 * Input:
 *   R0 = pointer to null-terminated command string
 *
 * Output:
 *   R0 = 0   for "status"
 *   R0 = 1   for "set normal"
 *   R0 = 2   for "set warning"
 *   R0 = 3   for "set critical"
 *   R0 = 255 for an invalid command
 *
 * This routine checks the command characters directly.
 * It is called by the C serial-command processing function.
 * ============================================================ */

.type ASM_ParseCommand, %function
.thumb_func

ASM_ParseCommand:
    PUSH {R4, LR}
    MOV R4, R0

/* Check "status" */

check_status:
    LDRB R1, [R4, #0]
    CMP R1, #115
    BNE check_normal

    LDRB R1, [R4, #1]
    CMP R1, #116
    BNE check_normal

    LDRB R1, [R4, #2]
    CMP R1, #97
    BNE check_normal

    LDRB R1, [R4, #3]
    CMP R1, #116
    BNE check_normal

    LDRB R1, [R4, #4]
    CMP R1, #117
    BNE check_normal

    LDRB R1, [R4, #5]
    CMP R1, #115
    BNE check_normal

    LDRB R1, [R4, #6]
    CMP R1, #0
    BNE check_normal

    MOVS R0, #0
    POP {R4, PC}


/* Check "set normal" */

check_normal:
    LDRB R1, [R4, #0]
    CMP R1, #115
    BNE check_warning

    LDRB R1, [R4, #1]
    CMP R1, #101
    BNE check_warning

    LDRB R1, [R4, #2]
    CMP R1, #116
    BNE check_warning

    LDRB R1, [R4, #3]
    CMP R1, #32
    BNE check_warning

    LDRB R1, [R4, #4]
    CMP R1, #110
    BNE check_warning

    LDRB R1, [R4, #5]
    CMP R1, #111
    BNE check_warning

    LDRB R1, [R4, #6]
    CMP R1, #114
    BNE check_warning

    LDRB R1, [R4, #7]
    CMP R1, #109
    BNE check_warning

    LDRB R1, [R4, #8]
    CMP R1, #97
    BNE check_warning

    LDRB R1, [R4, #9]
    CMP R1, #108
    BNE check_warning

    LDRB R1, [R4, #10]
    CMP R1, #0
    BNE check_warning

    MOVS R0, #1
    POP {R4, PC}


/* Check "set warning" */

check_warning:
    LDRB R1, [R4, #0]
    CMP R1, #115
    BNE check_critical

    LDRB R1, [R4, #1]
    CMP R1, #101
    BNE check_critical

    LDRB R1, [R4, #2]
    CMP R1, #116
    BNE check_critical

    LDRB R1, [R4, #3]
    CMP R1, #32
    BNE check_critical

    LDRB R1, [R4, #4]
    CMP R1, #119
    BNE check_critical

    LDRB R1, [R4, #5]
    CMP R1, #97
    BNE check_critical

    LDRB R1, [R4, #6]
    CMP R1, #114
    BNE check_critical

    LDRB R1, [R4, #7]
    CMP R1, #110
    BNE check_critical

    LDRB R1, [R4, #8]
    CMP R1, #105
    BNE check_critical

    LDRB R1, [R4, #9]
    CMP R1, #110
    BNE check_critical

    LDRB R1, [R4, #10]
    CMP R1, #103
    BNE check_critical

    LDRB R1, [R4, #11]
    CMP R1, #0
    BNE check_critical

    MOVS R0, #2
    POP {R4, PC}


/* Check "set critical" */

check_critical:
    LDRB R1, [R4, #0]
    CMP R1, #115
    BNE invalid_command

    LDRB R1, [R4, #1]
    CMP R1, #101
    BNE invalid_command

    LDRB R1, [R4, #2]
    CMP R1, #116
    BNE invalid_command

    LDRB R1, [R4, #3]
    CMP R1, #32
    BNE invalid_command

    LDRB R1, [R4, #4]
    CMP R1, #99
    BNE invalid_command

    LDRB R1, [R4, #5]
    CMP R1, #114
    BNE invalid_command

    LDRB R1, [R4, #6]
    CMP R1, #105
    BNE invalid_command

    LDRB R1, [R4, #7]
    CMP R1, #116
    BNE invalid_command

    LDRB R1, [R4, #8]
    CMP R1, #105
    BNE invalid_command

    LDRB R1, [R4, #9]
    CMP R1, #99
    BNE invalid_command

    LDRB R1, [R4, #10]
    CMP R1, #97
    BNE invalid_command

    LDRB R1, [R4, #11]
    CMP R1, #108
    BNE invalid_command

    LDRB R1, [R4, #12]
    CMP R1, #0
    BNE invalid_command

    MOVS R0, #3
    POP {R4, PC}


/* Invalid command */

invalid_command:
    MOVS R0, #255
    POP {R4, PC}

.size ASM_ParseCommand, .-ASM_ParseCommand

.align 2
