option casemap:none
extern AdsHook:proc, FrictionHook:proc, RotationHook:proc
extern g_adsContinue:qword, g_adsSkip:qword
extern g_frictionContinue:qword, g_rotationContinue:qword
extern AccelerationGateHook:proc, g_accelerationGateContinue:qword
public TestAds, TestFriction, TestRotation, TestAccelerationGate

.const
Skipped REAL4 -999.0

.code
TestAds proc
    push rbp
    sub rsp, 40h
    mov rbp, rsp
    movaps [rsp], xmm6
    movaps [rsp+10h], xmm9
    movaps [rsp+20h], xmm11
    movaps [rsp+30h], xmm12
    lea rax, AdsTestContinue
    mov g_adsContinue, rax
    lea rax, AdsTestSkip
    mov g_adsSkip, rax
    movaps xmm9, xmm0
    movaps xmm12, xmm1
    xorps xmm11, xmm11
    subss xmm9, xmm12
    jmp AdsHook
AdsTestContinue:
    movaps xmm0, xmm9
    jmp AdsTestReturn
AdsTestSkip:
    movss xmm0, Skipped
AdsTestReturn:
    movaps xmm6, [rsp]
    movaps xmm9, [rsp+10h]
    movaps xmm11, [rsp+20h]
    movaps xmm12, [rsp+30h]
    add rsp, 40h
    pop rbp
    ret
TestAds endp

TestFriction proc
    sub rsp, 18h
    movaps [rsp], xmm9
    lea rax, FrictionTestContinue
    mov g_frictionContinue, rax
    movaps xmm9, xmm0
    jmp FrictionHook
FrictionTestContinue:
    movaps xmm0, xmm9
    movaps xmm9, [rsp]
    add rsp, 18h
    ret
TestFriction endp

TestRotation proc
    push rsi
    mov rsi, rcx
    lea rax, RotationTestContinue
    mov g_rotationContinue, rax
    movss xmm0, dword ptr [rdx]
    movss xmm1, dword ptr [rdx+4]
    jmp RotationHook
RotationTestContinue:
    movss dword ptr [rsi], xmm0
    movss dword ptr [rsi+4], xmm1
    pop rsi
    ret
TestRotation endp
TestAccelerationGate proc
    push rbp
    push rsi
    sub rsp, 48h
    lea rbp, [rsp+38h]
    mov byte ptr [rbp-10h], 0
    mov sil, cl
    lea rax, AccelerationGateTestContinue
    mov g_accelerationGateContinue, rax
    jmp AccelerationGateHook
AccelerationGateTestContinue:
    mov eax, r9d
    add rsp, 48h
    pop rsi
    pop rbp
    ret
TestAccelerationGate endp
end
