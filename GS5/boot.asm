; GStation 5 Bootloader
; BIOS x86, 16-bit -> 32-bit protected mode

BITS 16
ORG 0x7C00

KERNEL_SEGMENT equ 0x1000
KERNEL_SECTORS equ 64

start:
    cli

    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax

    mov sp, 0x7C00

    sti

    mov [boot_drive], dl

    mov si, boot_message
    call print_string

    ; Load kernel at physical address 0x10000.
    ; The next 64 sectors contain the kernel.

    mov byte [sector], 2
    mov byte [head], 0
    mov byte [cylinder], 0

    mov word [load_segment], KERNEL_SEGMENT
    mov word [remaining], KERNEL_SECTORS

load_kernel:

    mov ax, [load_segment]
    mov es, ax

    xor bx, bx

    mov ah, 0x02
    mov al, 1

    mov ch, [cylinder]
    mov cl, [sector]
    mov dh, [head]
    mov dl, [boot_drive]

    int 0x13

    jc disk_error

    ; Advance destination by 512 bytes.

    add word [load_segment], 0x20

    ; Next floppy sector.

    inc byte [sector]

    cmp byte [sector], 19
    jb sector_ready

    mov byte [sector], 1

    inc byte [head]

    cmp byte [head], 2
    jb sector_ready

    mov byte [head], 0
    inc byte [cylinder]

sector_ready:

    dec word [remaining]
    jnz load_kernel

    ; Initialize VGA mode 13h: 320x200x8.

    mov ax, 0x0013
    int 0x10

    ; Disable interrupts before protected mode.

    cli

    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:protected_mode

disk_error:

    mov si, error_message
    call print_string

halt:
    cli
    hlt
    jmp halt

print_string:

    lodsb

    test al, al
    jz .done

    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10

    jmp print_string

.done:
    ret

boot_message db 'GStation 5: Loading C kernel...',13,10,0
error_message db 'Disk read failed!',13,10,0

boot_drive db 0
sector db 2
head db 0
cylinder db 0

load_segment dw 0
remaining dw 0

; Global Descriptor Table

gdt_start:

gdt_null:
    dq 0

gdt_code:
    dw 0xFFFF
    dw 0
    db 0
    db 10011010b
    db 11001111b
    db 0

gdt_data:
    dw 0xFFFF
    dw 0
    db 0
    db 10010010b
    db 11001111b
    db 0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

BITS 32

protected_mode:

    mov ax, 0x10

    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov esp, 0x90000

    ; Physical address of kernel

    mov eax, 0x10000

    call eax

.forever:
    cli
    hlt
    jmp .forever

times 510-($-$$) db 0
dw 0xAA55