/* Included inside each private ESI line handler. LINE_PIXEL specializes
 * the palette address and byte reads for the two native commands. */
    __asm {
        mov eax, dword ptr [esi + 4]
        mov ecx, dword ptr [esi + 0x10]
        sar eax, 8
        sar ecx, 8
        mov ebx, dword ptr [esi + 0x20]
        mov edx, dword ptr [esi + 0x24]
        cmp eax, ecx
        jle shade_ordered
        xchg ebx, edx
shade_ordered:
        sub edx, ebx
        mov dword ptr LINE_WORK.shade_delta, edx
        mov dword ptr LINE_STEPS.current_shade, ebx
    }
    LINE_PALETTE_BASE()
    __asm {
        mov dword ptr LINE_WORK.lookup_base, ebx
        mov ebx, dword ptr [esi + 8]
        mov edx, dword ptr [esi + 0x14]
        sar ebx, 8
        sar edx, 8
        cmp eax, ecx
        jle check_left
        xchg ecx, eax
        xchg ebx, edx
check_left:
        cmp eax, dword ptr g_lisaRasterCommandClip.left
        jl clip_left
check_right:
        cmp ecx, dword ptr g_lisaRasterCommandClip.right
        jg clip_right
sort_y:
        cmp ebx, edx
        jg up_check_bottom
        cmp edx, dword ptr g_lisaRasterCommandClip.bottom
        jg clip_down_bottom
down_check_top:
        cmp ebx, dword ptr g_lisaRasterCommandClip.top
        jge draw
        jmp clip_down_top
up_check_bottom:
        cmp ebx, dword ptr g_lisaRasterCommandClip.bottom
        jg clip_up_bottom
    }
up_check_top:
    __asm {
        cmp edx, dword ptr g_lisaRasterCommandClip.top
        jl clip_up_top
    }
draw:
    __asm {
        mov esi, dword ptr g_lisaRowOffsets[ebx*4]
        add esi, eax
        add esi, dword ptr g_lisaRasterCommandFrame
        sub ecx, eax
        sub edx, ebx
        inc ecx
        cmp edx, 0
        jl up_line
        inc edx
        cmp ecx, edx
        jg down_shallow
        mov eax, dword ptr LINE_WORK.shade_delta
        mov ebx, edx
        cdq
        idiv ebx
        mov word ptr LINE_STEPS.shade_step, ax
        mov eax, ebx
        xor edx, edx
        div cx
        mov word ptr LINE_STEPS.major_per_minor, ax
        xor ax, ax
        div cx
        mov word ptr LINE_STEPS.minor_remaining, cx
        mov word ptr LINE_STEPS.fraction, ax
        mov bx, word ptr LINE_STEPS.major_per_minor
        mov ecx, 0x7fff
        mov edx, dword ptr LINE_WORK.lookup_base
        jmp dword ptr LINE_TABLES[ebx*4 + LINE_BANK_DOWN_STEEP]
down_shallow:
        mov word ptr LINE_STEPS.minor_remaining, dx
        mov bx, dx
        mov eax, dword ptr LINE_WORK.shade_delta
        cdq
        idiv ecx
        mov word ptr LINE_STEPS.shade_step, ax
        mov eax, ecx
        xor edx, edx
        div bx
        mov word ptr LINE_STEPS.major_per_minor, ax
        xor ax, ax
        div bx
        mov word ptr LINE_STEPS.fraction, ax
        mov bx, word ptr LINE_STEPS.major_per_minor
        mov ecx, 0x7fff
        mov edx, dword ptr LINE_WORK.lookup_base
        jmp dword ptr LINE_TABLES[ebx*4 + LINE_BANK_DOWN_SHALLOW]
up_line:
        neg edx
        inc edx
        cmp ecx, edx
        jg up_shallow
        mov eax, dword ptr LINE_WORK.shade_delta
        mov ebx, edx
        cdq
        idiv ebx
        mov word ptr LINE_STEPS.shade_step, ax
        mov eax, ebx
        xor edx, edx
        div cx
        mov word ptr LINE_STEPS.major_per_minor, ax
        mov word ptr LINE_STEPS.minor_remaining, cx
        xor ax, ax
        div cx
        mov word ptr LINE_STEPS.fraction, ax
        mov bx, word ptr LINE_STEPS.major_per_minor
        mov ecx, 0x7fff
        mov edx, dword ptr LINE_WORK.lookup_base
        jmp dword ptr LINE_TABLES[ebx*4 + LINE_BANK_UP_STEEP]
up_shallow:
        mov word ptr LINE_STEPS.minor_remaining, dx
        mov ebx, edx
        mov eax, dword ptr LINE_WORK.shade_delta
        cdq
        idiv ecx
        mov word ptr LINE_STEPS.shade_step, ax
        mov eax, ecx
        xor edx, edx
        div bx
        mov word ptr LINE_STEPS.major_per_minor, ax
        xor ax, ax
        div bx
        mov word ptr LINE_STEPS.fraction, ax
        mov bx, word ptr LINE_STEPS.major_per_minor
        mov ecx, 0x7fff
        mov edx, dword ptr LINE_WORK.lookup_base
        jmp dword ptr LINE_TABLES[ebx*4 + LINE_BANK_UP_SHALLOW]
clip_right:
        cmp eax, dword ptr g_lisaRasterCommandClip.right
        jg Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr g_lisaRasterCommandClip.right
        sub edx, dword ptr LINE_WORK.first_x
        inc edx
        mov ebx, dword ptr LINE_WORK.last_x
        sub ebx, dword ptr LINE_WORK.first_x
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_y
        sub eax, dword ptr LINE_WORK.first_y
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        add edx, dword ptr LINE_WORK.first_y
        mov dword ptr LINE_WORK.last_y, edx
        mov eax, dword ptr g_lisaRasterCommandClip.right
        mov dword ptr LINE_WORK.last_x, eax
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp sort_y
clip_left:
        cmp ecx, dword ptr g_lisaRasterCommandClip.left
        jl Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr LINE_WORK.last_x
        sub edx, dword ptr g_lisaRasterCommandClip.left
        inc edx
        mov ebx, dword ptr LINE_WORK.last_x
        sub ebx, dword ptr LINE_WORK.first_x
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_y
        sub eax, dword ptr LINE_WORK.first_y
        mov ebx, eax
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        sub ebx, edx
        add dword ptr LINE_WORK.first_y, ebx
        mov eax, dword ptr g_lisaRasterCommandClip.left
        mov dword ptr LINE_WORK.first_x, eax
        mov ebx, dword ptr LINE_STEPS.current_shade
        add ebx, dword ptr LINE_WORK.shade_delta
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        sub ebx, edx
        mov dword ptr LINE_STEPS.current_shade, ebx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp check_right
clip_up_top:
        cmp ebx, dword ptr g_lisaRasterCommandClip.top
        jl Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr LINE_WORK.first_y
        sub edx, dword ptr g_lisaRasterCommandClip.top
        inc edx
        mov ebx, dword ptr LINE_WORK.first_y
        sub ebx, dword ptr LINE_WORK.last_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_x
        sub eax, dword ptr LINE_WORK.first_x
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        add edx, dword ptr LINE_WORK.first_x
        mov dword ptr LINE_WORK.last_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.top
        mov dword ptr LINE_WORK.last_y, eax
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp draw
clip_up_bottom:
        cmp edx, dword ptr g_lisaRasterCommandClip.bottom
        jg Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr g_lisaRasterCommandClip.bottom
        sub edx, dword ptr LINE_WORK.last_y
        inc edx
        mov ebx, dword ptr LINE_WORK.first_y
        sub ebx, dword ptr LINE_WORK.last_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_x
        sub eax, dword ptr LINE_WORK.first_x
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        neg edx
        add edx, dword ptr LINE_WORK.last_x
        mov dword ptr LINE_WORK.first_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.bottom
        mov dword ptr LINE_WORK.first_y, eax
        mov ebx, dword ptr LINE_STEPS.current_shade
        add ebx, dword ptr LINE_WORK.shade_delta
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        sub ebx, edx
        mov dword ptr LINE_STEPS.current_shade, ebx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp up_check_top
clip_down_bottom:
        cmp ebx, dword ptr g_lisaRasterCommandClip.bottom
        jg Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr g_lisaRasterCommandClip.bottom
        sub edx, dword ptr LINE_WORK.first_y
        inc edx
        mov ebx, dword ptr LINE_WORK.last_y
        sub ebx, dword ptr LINE_WORK.first_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_x
        sub eax, dword ptr LINE_WORK.first_x
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        add edx, dword ptr LINE_WORK.first_x
        mov dword ptr LINE_WORK.last_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.bottom
        mov dword ptr LINE_WORK.last_y, eax
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp down_check_top
clip_down_top:
        cmp edx, dword ptr g_lisaRasterCommandClip.top
        jl Lisa_RasterPacketLoop
        mov dword ptr LINE_WORK.first_x, eax
        mov dword ptr LINE_WORK.first_y, ebx
        mov dword ptr LINE_WORK.last_x, ecx
        mov dword ptr LINE_WORK.last_y, edx
        mov edx, dword ptr LINE_WORK.last_y
        sub edx, dword ptr g_lisaRasterCommandClip.top
        inc edx
        mov ebx, dword ptr LINE_WORK.last_y
        sub ebx, dword ptr LINE_WORK.first_y
        inc ebx
        xor eax, eax
        div ebx
        shr eax, 1
        mov dword ptr LINE_WORK.ratio31, eax
        mov eax, dword ptr LINE_WORK.last_x
        sub eax, dword ptr LINE_WORK.first_x
        add eax, eax
        imul dword ptr LINE_WORK.ratio31
        neg edx
        add edx, dword ptr LINE_WORK.last_x
        mov dword ptr LINE_WORK.first_x, edx
        mov eax, dword ptr g_lisaRasterCommandClip.top
        mov dword ptr LINE_WORK.first_y, eax
        mov ebx, dword ptr LINE_STEPS.current_shade
        add ebx, dword ptr LINE_WORK.shade_delta
        mov eax, dword ptr LINE_WORK.shade_delta
        shl eax, 1
        imul dword ptr LINE_WORK.ratio31
        mov dword ptr LINE_WORK.shade_delta, edx
        sub ebx, edx
        mov dword ptr LINE_STEPS.current_shade, ebx
        mov eax, dword ptr LINE_WORK.first_x
        mov ebx, dword ptr LINE_WORK.first_y
        mov ecx, dword ptr LINE_WORK.last_x
        mov edx, dword ptr LINE_WORK.last_y
        jmp draw
        mov ebx, dword ptr LINE_STEPS.current_shade
down_steep_general_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_steep_general_no_carry
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
down_steep_general_no_carry:
        mov ax, word ptr LINE_STEPS.major_per_minor
down_steep_general_repeat:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
        dec ax
        jne down_steep_general_repeat
        inc esi
        dec word ptr LINE_STEPS.minor_remaining
        jne down_steep_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_steep1_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_steep1_no_carry
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
down_steep1_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_steep1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_steep2_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_steep2_no_carry
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
down_steep2_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_steep2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_steep3_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_steep3_no_carry
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
down_steep3_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_steep3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_steep4_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_steep4_no_carry
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
down_steep4_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_steep4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_shallow_general_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_shallow_general_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
down_shallow_general_no_carry:
        mov ax, word ptr LINE_STEPS.major_per_minor
down_shallow_general_repeat:
    }
    LINE_PIXEL()
    __asm {
        inc esi
        dec ax
        jne down_shallow_general_repeat
        add esi, dword ptr g_lisaRasterizerWidth
        dec word ptr LINE_STEPS.minor_remaining
        jne down_shallow_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_shallow1_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_shallow1_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
down_shallow1_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_shallow2_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_shallow2_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
down_shallow2_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_shallow2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_shallow3_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_shallow3_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
down_shallow3_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_shallow3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
down_shallow4_run:
        add cx, word ptr LINE_STEPS.fraction
        jae down_shallow4_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
down_shallow4_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_forward
        dec word ptr LINE_STEPS.minor_remaining
        jne down_shallow4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_steep_general_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_steep_general_no_carry
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep_general_no_carry:
        mov ax, word ptr LINE_STEPS.major_per_minor
up_steep_general_repeat:
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
        dec ax
        jne up_steep_general_repeat
        inc esi
        dec word ptr LINE_STEPS.minor_remaining
        jne up_steep_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_steep1_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_steep1_no_carry
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep1_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_steep1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_steep2_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_steep2_no_carry
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep2_no_carry:
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_steep2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_steep3_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_steep3_no_carry
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep3_no_carry:
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_steep3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_steep4_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_steep4_no_carry
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
up_steep4_no_carry:
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        sub esi, dword ptr g_lisaRasterizerWidth
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_steep4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_shallow_general_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_shallow_general_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
up_shallow_general_no_carry:
        mov ax, word ptr LINE_STEPS.major_per_minor
up_shallow_general_repeat:
    }
    LINE_PIXEL()
    __asm {
        inc esi
        dec ax
        jne up_shallow_general_repeat
        sub esi, dword ptr g_lisaRasterizerWidth
        dec word ptr LINE_STEPS.minor_remaining
        jne up_shallow_general_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_shallow1_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_shallow1_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
up_shallow1_no_carry:
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_shallow1_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_shallow2_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_shallow2_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
up_shallow2_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_shallow2_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_shallow3_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_shallow3_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
up_shallow3_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_shallow3_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
        mov ebx, dword ptr LINE_STEPS.current_shade
up_shallow4_run:
        add cx, word ptr LINE_STEPS.fraction
        jae up_shallow4_no_carry
    }
    LINE_PIXEL()
    __asm {
        inc esi
up_shallow4_no_carry:
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        inc esi
    }
    LINE_PIXEL()
    __asm {
        add esi, dword ptr WIDTH_STEPS.step_backward
        dec word ptr LINE_STEPS.minor_remaining
        jne up_shallow4_run
        jmp Lisa_ExecuteRasterCommands + LISA_PACKET_LOOP_OFFSET
    }
