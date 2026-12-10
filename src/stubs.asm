option casemap:none
extern g_strength:dword
extern g_adsContinue:qword, g_adsSkip:qword
extern g_frictionContinue:qword, g_rotationContinue:qword
extern g_accelerationGateContinue:qword
public AdsHook, FrictionHook, RotationHook, AccelerationGateHook

.const
One REAL4 1.0

.code
AdsHook proc
    ; client+9B52C already evaluated I - O_eff in xmm9.
    pushfq
    push rax
    mov eax, g_strength
    cmp eax, 3F800000h
    je AdsOriginal
    test eax, eax
    jz AdsDisabled
    movd xmm0, eax
    mulss xmm9, xmm0
AdsOriginal:
    pop rax
    popfq
    movaps xmm6, xmm11
    lea rdx, [rbp-80h]
    jmp qword ptr [g_adsContinue]
AdsDisabled:
    pop rax
    popfq
    ; The function already zeroed its output at 9AF08.
    jmp qword ptr [g_adsSkip]
AdsHook endp

FrictionHook proc
    pushfq
    push rax
    mov eax, g_strength
    cmp eax, 3F800000h
    je FrictionOriginal
    movss xmm0, One
    test eax, eax
    jz FrictionSet
    movd xmm1, eax
    subss xmm0, xmm9
    mulss xmm0, xmm1
    movss xmm1, One
    subss xmm1, xmm0
    movss xmm0, xmm1
FrictionSet:
    movss xmm9, xmm0
FrictionOriginal:
    pop rax
    popfq
    movaps xmm0, xmm13
    movaps xmm1, xmm11
    jmp qword ptr [g_frictionContinue]
FrictionHook endp

RotationHook proc
    pushfq
    push rax
    mov eax, g_strength
    cmp eax, 3F800000h
    je RotationOriginal
    test eax, eax
    jz RotationDisabled
    ; xmm2 is dead at the original tail, which only stores xmm0/xmm1.
    movd xmm2, eax
    mulss xmm0, xmm2
    mulss xmm1, xmm2
RotationOriginal:
    pop rax
    popfq
    addss xmm0, dword ptr [rsi]
    addss xmm1, dword ptr [rsi+4]
    jmp qword ptr [g_rotationContinue]
RotationDisabled:
    pop rax
    popfq
    movss xmm0, dword ptr [rsi]
    movss xmm1, dword ptr [rsi+4]
    jmp qword ptr [g_rotationContinue]
RotationHook endp
AccelerationGateHook proc
    ; A target can suppress full-stick turn acceleration even with neutral friction.
    pushfq
    cmp dword ptr [g_strength], 0
    je AccelerationGateDisabled
    movzx r9d, sil
    jmp AccelerationGateContinue
AccelerationGateDisabled:
    mov r9d, 0
AccelerationGateContinue:
    popfq
    movss dword ptr [rsp+38h], xmm10
    jmp qword ptr [g_accelerationGateContinue]
AccelerationGateHook endp
end
