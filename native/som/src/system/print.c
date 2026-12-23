/* print.c: the print of a piece of memory, and of the program's code, which each kind of system finds in its own way. */
#include "system/print.h"

#include <string.h>

/* FNV-1a, eight bytes at a time. */
u32 print_of(const void *bytes, size_t size)
{
    const u64 PRIME = 0x100000001B3u;
    const u8 *at = bytes;
    u64 print = 0xCBF29CE484222325u;

    for (; size >= 8; size -= 8, at += 8) {
        u64 word;

        memcpy(&word, at, sizeof word);
        print = (print ^ word) * PRIME;
        print ^= print >> 32;
    }
    for (; size > 0; size--, at++)
        print = (print ^ *at) * PRIME;
    return (u32)(print ^ print >> 32);
}

#if defined(__APPLE__)

extern const u8 code_begin[] __asm__("section$start$__TEXT$__text");
extern const u8 code_end[] __asm__("section$end$__TEXT$__text");

u32 program_print(void) { return print_of(code_begin, (size_t)(code_end - code_begin)); }

#elif defined(_WIN32)

#include <windows.h>

u32 program_print(void)
{
    const u8 *program = (const u8 *)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *start = (const IMAGE_DOS_HEADER *)(const void *)program;
    const IMAGE_NT_HEADERS *head = (const IMAGE_NT_HEADERS *)(const void *)(program + start->e_lfanew);
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(head);

    for (int i = 0; i < head->FileHeader.NumberOfSections; i++, section++)
        if (section->Characteristics & IMAGE_SCN_CNT_CODE)
            return print_of(program + section->VirtualAddress, section->Misc.VirtualSize);
    return 0;
}

#else

#include <link.h>

extern const ElfW(Ehdr) __ehdr_start __attribute__((visibility("hidden")));

u32 program_print(void)
{
    const u8 *program = (const u8 *)&__ehdr_start;
    const ElfW(Phdr) *part = (const ElfW(Phdr) *)(const void *)(program + __ehdr_start.e_phoff);

    for (int i = 0; i < __ehdr_start.e_phnum; i++, part++)
        if (part->p_type == PT_LOAD && part->p_flags & PF_X)
            return print_of(program + part->p_vaddr, part->p_filesz);
    return 0;
}

#endif
