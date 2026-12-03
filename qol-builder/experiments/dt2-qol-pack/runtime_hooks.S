    .text
    .globl qol_personalize_finish
qol_personalize_finish:
    /* Every construction of Personalize builds the stock rows here.
       A4 holds the populated menu until the constructor restores it. */
    lea -16(%sp),%sp
    movem.l %d0-%d1/%a0-%a1,(%sp)
    move.l %a4,-(%sp)
    jsr qol_add_personalize_item
    addq.l #4,%sp
    movem.l (%sp),%d0-%d1/%a0-%a1
    lea 16(%sp),%sp
    movem.l 24(%sp),%d2-%d6/%a2-%a6
    lea 128(%sp),%sp
    rts
    /* Preserve the offsets of the existing hooks and runtime state. */
    nop
    nop

    .globl adopt_view
adopt_view:
    move.l 12(%sp),%a0
    move.l 8(%sp),-(%sp)
    move.l 8(%sp),-(%sp)
    jsr 0x4011a0ba
    addq.l #8,%sp
    rts

    .globl native_pattern_title
native_pattern_title:
    move.l 4(%sp),%a0
    move.l 8(%sp),4(%sp)
    jmp 0x4003f0f8

    .globl qol_header_title_hook
qol_header_title_hook:
    move.l %a2,-(%sp)
    move.l 8(%sp),-(%sp)
    move.l %a0,-(%sp)
    jsr qol_header_title
    lea 12(%sp),%sp
    rts

    .globl qol_midi_tick_hook
qol_midi_tick_hook:
    addq.l #1,qol_midi_clock
    addq.l #1,0x47ddec1c
    rts

    .globl qol_jump_tick_hook
qol_jump_tick_hook:
    tst.l 0x43158f84
    bne.s 2f
    tst.l qol_pending_jump
    bmi.s 1f
    /* Preserve the native registers used by the shadow transition. */
    lea -16(%sp),%sp
    movem.l %d0-%d1/%a0-%a1,(%sp)
    jsr qol_try_pattern_jump
    movem.l (%sp),%d0-%d1/%a0-%a1
    lea 16(%sp),%sp
1:
    tst.l 0x43158f84
2:
    rts

    .globl qol_midi_batch_hook
qol_midi_batch_hook:
    clr.l qol_midi_pending
    move.b %d0,0x44e26650
    rts

    .globl qol_midi_stage_hook
qol_midi_stage_hook:
    move.l qol_enabled,%d1
    btst #6,%d1
    beq.s 1f
    lea -16(%sp),%sp
    movem.l %d0-%d1/%a0-%a1,(%sp)
    move.l %d2,-(%sp)
    move.l 28(%sp),-(%sp)
    move.l 28(%sp),-(%sp)
    move.l 28(%sp),-(%sp)
    jsr qol_midi_stage
    lea 16(%sp),%sp
    movem.l (%sp),%d0-%d1/%a0-%a1
    lea 16(%sp),%sp
1:
    mvz.b 0x44e26650,%d1
    jmp 0x4012c3b4

    .globl qol_midi_flush_hook
qol_midi_flush_hook:
    move.l 4(%sp),-(%sp)
    move.l 4(%sp),-(%sp)
    jsr qol_midi_flush
    lea 16(%sp),%sp
    jmp 0x4012d388

    .globl native_confirmation
native_confirmation:
    move.l 4(%sp),%a0
    move.l 8(%sp),4(%sp)
    move.l 12(%sp),8(%sp)
    move.l 16(%sp),12(%sp)
    jmp 0x401b8528

    .globl track_copy_get
track_copy_get:
    move.l 4(%sp),%a0
    move.l 8(%sp),4(%sp)
    move.l 12(%sp),8(%sp)
    jmp 0x401ac67e

    .globl pattern_copy_get
pattern_copy_get:
    move.l 4(%sp),%a0
    jmp 0x401a7650

    .globl pattern_undo_get
pattern_undo_get:
    move.l 4(%sp),%a0
    move.l 8(%sp),4(%sp)
    jmp 0x401a76e8

    .globl parameter_copy_get
parameter_copy_get:
    move.l 4(%sp),%a0
    move.l 8(%sp),4(%sp)
    move.l 12(%sp),8(%sp)
    jmp 0x401a77c2

    .globl qol_pattern_edit_hook
qol_pattern_edit_hook:
    lea 4(%sp),%a0
    move.l (%sp),-(%sp)
    move.l %a2,-(%sp)
    move.l %a0,-(%sp)
    jsr qol_edit_patterns
    lea 12(%sp),%sp
    rts

    .globl qol_cell_paste_hook
qol_cell_paste_hook:
    lea 4(%sp),%a0
    move.l (%sp),-(%sp)
    move.l %a2,-(%sp)
    move.l %a0,-(%sp)
    jsr qol_paste_cells
    lea 12(%sp),%sp
    rts

    .globl qol_setup_paste_hook
qol_setup_paste_hook:
    lea 4(%sp),%a0
    move.l (%sp),-(%sp)
    move.l %a2,-(%sp)
    move.l %a0,-(%sp)
    jsr qol_paste_setup
    lea 12(%sp),%sp
    rts

    .globl qol_convert_paste_hook
qol_convert_paste_hook:
    pea 1.w
    move.l %a3,-(%sp)
    move.l %a2,-(%sp)
    jsr qol_convert_paste_midi
    lea 12(%sp),%sp
    rts

    .globl native_paste_song_row
native_paste_song_row:
    link.w %fp,#-156
    movem.l %d2-%d6/%a2-%a5,(%sp)
    jmp 0x40082d40

    .globl qol_parameter_paste_hook
qol_parameter_paste_hook:
    move.l %a2,-(%sp)
    move.l 16(%sp),-(%sp)
    move.l 16(%sp),-(%sp)
    move.l 16(%sp),-(%sp)
    jsr qol_paste_parameters
    lea 16(%sp),%sp
    rts

    .globl native_format_value
native_format_value:
    move.l 4(%sp),%d0
    cmp.l qol_formatter_limit,%d0
    jmp 0x400c895c

