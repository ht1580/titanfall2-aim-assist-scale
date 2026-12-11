option casemap:none
extern g_strength:dword, g_adsStrength:dword, g_rotationStrength:dword, g_turnSuppression:dword
extern g_adsContinue:qword, g_adsSkip:qword
extern g_frictionContinue:qword, g_rotationContinue:qword
extern g_accelerationGateContinue:qword
extern g_accelerationOutputContinue:qword, g_accelerationNoPlayer:qword
public AdsHook, FrictionHook, RotationHook, AccelerationGateHook, AccelerationOutputHook

.const
One REAL4 1.0
MinAdsDeltaFraction REAL4 -0.95

.code
AdsHook proc
    ; client+9B52C already evaluated I - O_eff in xmm9.
    pushfq
    push rax
    mov eax, g_adsStrength
    cmp eax, 3F800000h
    je AdsOriginal
    test eax, eax
    jz AdsDisabled
    movd xmm0, eax
    mulss xmm9, xmm0
    cmp eax, 3F800000h
    jbe AdsOriginal
    ; Preserve a positive ADS radius in personal builds above stock strength.
    movss xmm0, MinAdsDeltaFraction
    mulss xmm0, xmm12
    maxss xmm9, xmm0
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
    cmp eax, 3F800000h
    jbe FrictionSet
    xorps xmm1, xmm1
    maxss xmm0, xmm1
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
    mov eax, g_rotationStrength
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
    ; At stock strength, keep the original gate and ramp reset.
    ; Otherwise compute the ordinary ramp, then scale its target-dependent output.
    pushfq
    cmp dword ptr [g_turnSuppression], 3F800000h
    jb AccelerationGateDisabled
    movzx r9d, sil
    jmp AccelerationGateContinue
AccelerationGateDisabled:
    mov r9d, 0
AccelerationGateContinue:
    popfq
    movss dword ptr [rsp+38h], xmm10
    jmp qword ptr [g_accelerationGateContinue]
AccelerationGateHook endp

AccelerationOutputHook proc
    test sil, sil
    jz AccelerationOutputOriginal
    push rax
    mov eax, g_turnSuppression
    test eax, eax
    jz AccelerationOutputRestore
    cmp eax, 3F800000h
    jae AccelerationOutputRestore
    movd xmm0, eax
    movss xmm1, One
    subss xmm1, xmm0
    ; sil survives the call to 0xA0B80. Its two output values are local floats.
    ; xmm0 and xmm1 are volatile and have no live value after this void call.
    movss xmm0, dword ptr [rbp+90h]
    mulss xmm0, xmm1
    movss dword ptr [rbp+90h], xmm0
    movss xmm0, dword ptr [rbp+0B0h]
    mulss xmm0, xmm1
    movss dword ptr [rbp+0B0h], xmm0
AccelerationOutputRestore:
    pop rax
AccelerationOutputOriginal:
    test rdi, rdi
    jz AccelerationNoPlayer
    jmp qword ptr [g_accelerationOutputContinue]
AccelerationNoPlayer:
    jmp qword ptr [g_accelerationNoPlayer]
AccelerationOutputHook endp
end
