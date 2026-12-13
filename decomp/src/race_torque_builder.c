#include "crt_float_to_integer.h"
/* Complete original three-segment torque polynomial; filename unproven. */
#include "race_torque_builder.h"
#include <limits.h>

typedef char TorqueBuilderScalarWidths[(sizeof(int32_t)==4 && sizeof(float)==4 && sizeof(int16_t)==2 && CHAR_BIT==8)?1:-1];
const float g_torqueBuilderLeadSlope=1.2f; /* VA004793C8 */
const float g_torqueBuilderLeadTwice=2.4f; /* VA004793CC */
const float g_torqueBuilderTwice=2.0f; /* VA004793D0 */

#include <stddef.h>
/* Borrowed words retain integer/float reuse without allocating a second frame. */
typedef union TorqueScratchWord { uint32_t bits; int32_t integer; float real; } TorqueScratchWord;
typedef struct TorqueBuilderFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    TorqueScratchWord words[19];
    uint32_t return_address;
    int32_t x0,y0,x1,y1,x2,y2,x3,y3;
    volatile int16_t *output;
} TorqueBuilderFrame;
enum { TB_LOCALS=sizeof(((TorqueBuilderFrame *)0)->words), TB_EARLY_Y2=6*sizeof(int32_t),
    TB_W0=offsetof(TorqueBuilderFrame,words)+0*sizeof(TorqueScratchWord),
    TB_W1=offsetof(TorqueBuilderFrame,words)+1*sizeof(TorqueScratchWord),
    TB_W2=offsetof(TorqueBuilderFrame,words)+2*sizeof(TorqueScratchWord),
    TB_W3=offsetof(TorqueBuilderFrame,words)+3*sizeof(TorqueScratchWord),
    TB_W4=offsetof(TorqueBuilderFrame,words)+4*sizeof(TorqueScratchWord),
    TB_W5=offsetof(TorqueBuilderFrame,words)+5*sizeof(TorqueScratchWord),
    TB_W6=offsetof(TorqueBuilderFrame,words)+6*sizeof(TorqueScratchWord),
    TB_W7=offsetof(TorqueBuilderFrame,words)+7*sizeof(TorqueScratchWord),
    TB_W8=offsetof(TorqueBuilderFrame,words)+8*sizeof(TorqueScratchWord),
    TB_W9=offsetof(TorqueBuilderFrame,words)+9*sizeof(TorqueScratchWord),
    TB_W10=offsetof(TorqueBuilderFrame,words)+10*sizeof(TorqueScratchWord),
    TB_W11=offsetof(TorqueBuilderFrame,words)+11*sizeof(TorqueScratchWord),
    TB_W12=offsetof(TorqueBuilderFrame,words)+12*sizeof(TorqueScratchWord),
    TB_W13=offsetof(TorqueBuilderFrame,words)+13*sizeof(TorqueScratchWord),
    TB_W14=offsetof(TorqueBuilderFrame,words)+14*sizeof(TorqueScratchWord),
    TB_W15=offsetof(TorqueBuilderFrame,words)+15*sizeof(TorqueScratchWord),
    TB_W16=offsetof(TorqueBuilderFrame,words)+16*sizeof(TorqueScratchWord),
    TB_W17=offsetof(TorqueBuilderFrame,words)+17*sizeof(TorqueScratchWord),
    TB_W18=offsetof(TorqueBuilderFrame,words)+18*sizeof(TorqueScratchWord),
    TB_X0=offsetof(TorqueBuilderFrame,x0),
    TB_Y0=offsetof(TorqueBuilderFrame,y0),
    TB_X1=offsetof(TorqueBuilderFrame,x1),
    TB_Y1=offsetof(TorqueBuilderFrame,y1),
    TB_X2=offsetof(TorqueBuilderFrame,x2),
    TB_Y2=offsetof(TorqueBuilderFrame,y2),
    TB_X3=offsetof(TorqueBuilderFrame,x3),
    TB_Y3=offsetof(TorqueBuilderFrame,y3),
    TB_OUTPUT=offsetof(TorqueBuilderFrame,output) };
typedef char TorqueWordSize[(sizeof(TorqueScratchWord)==4) ? 1 : -1];
typedef char TorqueFrameSize[(sizeof(TorqueBuilderFrame)==132 && TB_LOCALS==76 && offsetof(TorqueBuilderFrame,words)==16 && offsetof(TorqueBuilderFrame,return_address)==92) ? 1 : -1];
typedef char TorqueArg_x0[(TB_X0==96) ? 1 : -1];
typedef char TorqueArg_y0[(TB_Y0==100) ? 1 : -1];
typedef char TorqueArg_x1[(TB_X1==104) ? 1 : -1];
typedef char TorqueArg_y1[(TB_Y1==108) ? 1 : -1];
typedef char TorqueArg_x2[(TB_X2==112) ? 1 : -1];
typedef char TorqueArg_y2[(TB_Y2==116) ? 1 : -1];
typedef char TorqueArg_x3[(TB_X3==120) ? 1 : -1];
typedef char TorqueArg_y3[(TB_Y3==124) ? 1 : -1];
typedef char TorqueArg_output[(TB_OUTPUT==128) ? 1 : -1];

/* @original sub_00411DC0 (IGN_WIN.EXE @ 0x00411DC0, original source unknown)
 * @fidelity EXACT
 * Native ordered schedule; see windows_race_setup_native_matching.md.
 */
__declspec(naked)
void sub_00411DC0(int32_t x0,int32_t y0,int32_t x1,int32_t y1,
                 int32_t x2,int32_t y2,int32_t x3,int32_t y3,
                 volatile int16_t *output)
{
    __asm {
        mov ecx, dword ptr [esp + TB_EARLY_Y2]
        sub esp, TB_LOCALS
        mov eax, ecx
        nop
        push ebx
        push esi
        push edi
        push ebp
        mov edi, dword ptr [esp + TB_Y0]
        mov ebx, dword ptr [esp + TB_X0]
        sub eax, edi
        mov dword ptr [esp + TB_W3], eax
        mov eax, dword ptr [esp + TB_X2]
        fild dword ptr [esp + TB_W3]
        sub eax, ebx
        mov edx, dword ptr [esp + TB_Y1]
        mov dword ptr [esp + TB_W3], eax
        mov eax, dword ptr [esp + TB_Y3]
        fild dword ptr [esp + TB_W3]
        sub eax, edx
        mov esi, dword ptr [esp + TB_X3]
        mov ebp, esi
        mov dword ptr [esp + TB_W3], eax
        fild dword ptr [esp + TB_W3]
        fxch st(1)
        fdivp st(2), st
        mov eax, dword ptr [esp + TB_X1]
        sub ebp, eax
        mov dword ptr [esp + TB_W3], ebp
        mov ebp, eax
        sub ebp, ebx
        mov dword ptr [esp + TB_W2], ebp
        mov ebx, ebp
        imul ebx, ebp
        fild dword ptr [esp + TB_W3]
        fxch st(2)
        fstp dword ptr [esp + TB_W8]
        fdivrp st(1), st
        mov dword ptr [esp + TB_W3], ebp
        mov ebp, edi
        sub ebp, edx
        add ebp, ebp
        fild dword ptr [esp + TB_W3]
        fld dword ptr [esp + TB_W8]
        fadd dword ptr [g_torqueBuilderLeadSlope]
        fxch st(2)
        fstp dword ptr [esp + TB_W9]
        fmul st(1), st
        mov dword ptr [esp + TB_W3], ebp
        mov ebp, ebx
        fild dword ptr [esp + TB_W3]
        fld dword ptr [esp + TB_W8]
        fadd dword ptr [g_torqueBuilderLeadTwice]
        fxch st(1)
        faddp st(3), st
        imul ebp, dword ptr [esp + TB_W2]
        mov dword ptr [esp + TB_W3], ebp
        mov ebp, edx
        fild dword ptr [esp + TB_W3]
        sub ebp, edi
        fdivp st(3), st
        lea ebp, [ebp + ebp*2]
        mov dword ptr [esp + TB_W11], ebp
        fmulp st(1), st
        fild dword ptr [esp + TB_W11]
        fild dword ptr [esp + TB_Y0]
        fxch st(3)
        fstp dword ptr [esp + TB_W3]
        fsubrp st(1), st
        mov dword ptr [esp + TB_W11], ebx
        fild dword ptr [esp + TB_W11]
        fdivp st(1), st
        fstp dword ptr [esp + TB_W11]
        fstp dword ptr [esp + TB_W15]
        mov edi, dword ptr [esp + TB_X2]
        fld dword ptr [esp + TB_W8]
        fadd dword ptr [esp + TB_W9]
        sub edi, eax
        mov eax, edx
        mov ebx, edi
        sub eax, ecx
        add eax, eax
        mov dword ptr [esp + TB_W0], edi
        fild dword ptr [esp + TB_W0]
        imul ebx, edi
        fmul st(1), st
        mov dword ptr [esp + TB_W0], eax
        mov eax, ebx
        fild dword ptr [esp + TB_W0]
        fld dword ptr [esp + TB_W8]
        fmul dword ptr [g_torqueBuilderTwice]
        fxch st(1)
        faddp st(3), st
        fadd dword ptr [esp + TB_W9]
        imul eax, edi
        mov dword ptr [esp + TB_W0], eax
        mov eax, ecx
        fild dword ptr [esp + TB_W0]
        sub eax, edx
        fdivp st(3), st
        lea ebp, [eax + eax*2]
        mov dword ptr [esp + TB_W0], ebp
        fmulp st(1), st
        fild dword ptr [esp + TB_W0]
        fild dword ptr [esp + TB_Y1]
        fxch st(3)
        fstp dword ptr [esp + TB_W4]
        fsubrp st(1), st
        mov eax, dword ptr [esp + TB_X2]
        mov dword ptr [esp + TB_W0], ebx
        fild dword ptr [esp + TB_W0]
        sub esi, eax
        mov edx, esi
        mov dword ptr [esp + TB_W0], esi
        fild dword ptr [esp + TB_W0]
        fxch st(1)
        fdivp st(2), st
        mov eax, ecx
        imul edx, esi
        mov ebx, dword ptr [esp + TB_Y3]
        sub eax, ebx
        add eax, eax
        mov dword ptr [esp + TB_W0], eax
        mov eax, edx
        imul eax, esi
        fild dword ptr [esp + TB_W0]
        fxch st(3)
        fstp dword ptr [esp + TB_W16]
        fld dword ptr [esp + TB_W9]
        fmul st, st(1)
        fxch st(2)
        fstp dword ptr [esp + TB_W12]
        fld dword ptr [esp + TB_W9]
        fmul dword ptr [g_torqueBuilderTwice]
        fxch st(3)
        faddp st(2), st
        mov dword ptr [esp + TB_W0], eax
        mov eax, ebx
        fild dword ptr [esp + TB_W0]
        sub eax, ecx
        fdivp st(2), st
        lea ebp, [eax + eax*2]
        mov dword ptr [esp + TB_W0], ebp
        fmulp st(2), st
        fild dword ptr [esp + TB_W0]
        fild dword ptr [esp + TB_Y2]
        fxch st(2)
        fstp dword ptr [esp + TB_W5]
        fsubrp st(2), st
        mov dword ptr [esp + TB_W0], edx
        fild dword ptr [esp + TB_W0]
        fdivp st(2), st
        fstp dword ptr [esp + TB_W17]
        fstp dword ptr [esp + TB_W13]
        xor ebp, ebp
        mov eax, dword ptr [esp + TB_W2]
        mov dword ptr [esp + TB_W1], ebp
        cmp eax, ebp
        jle short torque_second_begin
        mov ebx, dword ptr [esp + TB_OUTPUT]
        mov dword ptr [esp + TB_W1], eax
torque_first_segment:
        fld dword ptr [esp + TB_W3]
        add ebx, 2
        mov dword ptr [esp + TB_W0], ebp
        fild dword ptr [esp + TB_W0]
        inc ebp
        fmul st(1), st
        fxch st(1)
        fadd dword ptr [esp + TB_W11]
        fmul st, st(1)
        fadd dword ptr [g_torqueBuilderLeadSlope]
        fmulp st(1), st
        fadd dword ptr [esp + TB_W15]
        call _ftol
        mov word ptr [ebx - 2], ax
        mov ecx, dword ptr [esp + TB_W2]
        cmp ebp, ecx
        jl short torque_first_segment
torque_second_begin:
        xor ebx, ebx
        test edi, edi
        jle short torque_third_begin
        mov edx, dword ptr [esp + TB_OUTPUT]
        mov eax, dword ptr [esp + TB_W1]
        lea ebp, [edx + eax*2]
        add eax, edi
        mov dword ptr [esp + TB_W1], eax
torque_second_segment:
        fld dword ptr [esp + TB_W4]
        add ebp, 2
        mov dword ptr [esp + TB_W0], ebx
        fild dword ptr [esp + TB_W0]
        inc ebx
        fmul st(1), st
        fxch st(1)
        fadd dword ptr [esp + TB_W12]
        fmul st, st(1)
        fadd dword ptr [esp + TB_W8]
        fmulp st(1), st
        fadd dword ptr [esp + TB_W16]
        call _ftol
        mov word ptr [ebp - 2], ax
        cmp ebx, edi
        jl short torque_second_segment
torque_third_begin:
        xor ebx, ebx
        test esi, esi
        jle short torque_terminal_sample
        mov edx, dword ptr [esp + TB_OUTPUT]
        mov eax, dword ptr [esp + TB_W1]
        lea edi, [edx + eax*2]
        add eax, esi
        mov dword ptr [esp + TB_W1], eax
torque_third_segment:
        fld dword ptr [esp + TB_W5]
        add edi, 2
        mov dword ptr [esp + TB_W0], ebx
        fild dword ptr [esp + TB_W0]
        inc ebx
        fmul st(1), st
        fxch st(1)
        fadd dword ptr [esp + TB_W13]
        fmul st, st(1)
        fadd dword ptr [esp + TB_W9]
        fmulp st(1), st
        fadd dword ptr [esp + TB_W17]
        call _ftol
        mov word ptr [edi - 2], ax
        cmp ebx, esi
        jl short torque_third_segment
torque_terminal_sample:
        mov cx, word ptr [esp + TB_Y3]
        mov edx, dword ptr [esp + TB_OUTPUT]
        mov eax, dword ptr [esp + TB_W1]
        pop ebp
        mov word ptr [edx + eax*2], cx
        pop edi
        pop esi
        pop ebx
        add esp, TB_LOCALS
        ret
    }
}
