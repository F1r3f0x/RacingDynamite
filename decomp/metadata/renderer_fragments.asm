/* Two original orphan instruction spans, not callable C functions.
 * GNU Intel syntax; positive address-size ISA exception documented in
 * docs/ghidra/windows_renderer_fragment_assembly.md. No padding or byte data.
 */
.intel_syntax noprefix
.code32
.macro FRAGMENT_SUFFIX
    {load} add ecx, eax
    {load} mov bh, ch
    {load} adc bl, dl
    mov dh, byte ptr [ebx]
    test dh, dh
    {load} add ecx, eax
    {load} adc ebx, ebp
    {load} adc bh, dl
    {load} mov di, bx
    mov dh, byte ptr [edi]
    {load} add ecx, eax
    {load} adc ebx, ebp
    {load} adc bh, dl
    {load} mov di, bx
    mov dh, byte ptr [edi]
    {load} add ecx, eax
    {load} mov bh, ch
    {load} adc bl, dl
    mov dh, byte ptr [ebx]
    add esi, 123
    {load} mov di, bx
    adc ebx, 1234
    mov dh, byte ptr [edi]
    adc bh, 4
    {load} mov di, bx
    mov dh, byte ptr [edi]
    {load} add edx, esi
    {load} mov ebx, edx
    shr ebx, 16
    {load} mov bl, dh
    mov al, byte ptr [bx]
    add di, 80
.endm

.section .text$RF0,"ax",@progbits
.globl _Ignition_RendererLookupFragment
_Ignition_RendererLookupFragment:
    {load} add ecx, ebp
    {load} mov bh, ch
    {load} adc bl, dl
    mov al, byte ptr [ebx]
    mov ah, byte ptr [ebx + 65536]
    mov dh, byte ptr [eax]
    mov byte ptr [edi + esi], dh
    FRAGMENT_SUFFIX

.section .text$RF1,"ax",@progbits
.globl _Ignition_RendererRawFragment
_Ignition_RendererRawFragment:
    FRAGMENT_SUFFIX
