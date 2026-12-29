// The iOS 18 IdentityLookup entry points Whoscall calls, in Swift's calling convention:
// self in x20, indirect result in x8, async context in x22, thrown error in x20 on resume.
// Status tags are private to this file: 0 unknown, 1 disabled, 2 enabled.

.text
.p2align 2
// CallLookupExtensionStatus type metadata accessor -> (metadata, state 0 = complete)
.private_extern _wf_status_accessor
.globl _wf_status_accessor
_wf_status_accessor:
    adrp x0, _wf_status_storage@PAGE
    add  x0, x0, _wf_status_storage@PAGEOFF
    add  x0, x0, #8
    mov  x1, #0
    ret

// static CallLookupExtensionStatus.== (both operands by address) -> Bool
.p2align 2
.private_extern _wf_status_equal
.globl _wf_status_equal
_wf_status_equal:
    ldrb w8, [x0]
    ldrb w9, [x1]
    cmp  w8, w9
    cset w0, eq
    ret

// LiveCallerIDLookupManager type metadata accessor. The caller only passes the result on as
// `self` of `shared`, which ignores it. The empty tuple's metadata is a valid placeholder.
.p2align 2
.private_extern _wf_manager_accessor
.globl _wf_manager_accessor
_wf_manager_accessor:
    adrp x0, _$sytN@GOTPAGE
    ldr  x0, [x0, _$sytN@GOTPAGEOFF]
    add  x0, x0, #8
    mov  x1, #0
    ret

// static LiveCallerIDLookupManager.shared. An immortal native Swift object, so the caller's
// retain and release are harmless. Its members are only reached through the functions here.
.p2align 2
.private_extern _wf_manager_shared
.globl _wf_manager_shared
_wf_manager_shared:
    adrp x0, __swiftEmptyArrayStorage@GOTPAGE
    ldr  x0, [x0, __swiftEmptyArrayStorage@GOTPAGEOFF]
    ret

// LiveCallerIDLookupManager.status(forExtensionWithIdentifier:) -> .disabled, written to x8
.p2align 2
.private_extern _wf_manager_status
.globl _wf_manager_status
_wf_manager_status:
    mov  w9, #1
    strb w9, [x8]
    ret

// Any of the manager's `async throws` functions: throws at once.
.p2align 2
_wf_async_body:
    stp  x29, x30, [sp, #-16]!
    mov  x29, sp
    bl   _wf_make_error          // x22 is callee-saved in C
    mov  x20, x0
    ldp  x29, x30, [sp], #16
    ldr  x0, [x22, #8]           // context->ResumeParent
    br   x0

.section __TEXT,__const
// Async function pointer: relative address, context size (parent + resume function)
.p2align 3
.private_extern _wf_async_unavailable
.globl _wf_async_unavailable
_wf_async_unavailable:
    .long _wf_async_body - .
    .long 16

.p2align 2
.private_extern _wf_status_enabled
.globl _wf_status_enabled
_wf_status_enabled:
    .long 2

// Nominal type descriptors, for runtime code that asks for the type's name.
.p2align 2
_wf_module_descriptor:
    .long 0x40                          // module, unique
    .long 0                             // no parent
    .long _wf_module_name - .
.p2align 2
.private_extern _wf_status_descriptor
.globl _wf_status_descriptor
_wf_status_descriptor:
    .long 0x52                          // enum, unique
    .long _wf_module_descriptor - .
    .long _wf_status_name - .
    .long _wf_status_accessor - .
    .long 0                             // no reflection fields
    .long 0                             // no payload cases
    .long 3                             // empty cases
_wf_module_name:
    .asciz "IdentityLookup"
_wf_status_name:
    .asciz "CallLookupExtensionStatus"

.subsections_via_symbols
