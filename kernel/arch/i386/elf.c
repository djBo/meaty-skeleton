#include "kernel/elf.h"
#include <kernel/symbols.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>   // or your printf
//#include "kpanic.h"

// Where to load modules
#define MODULE_LOAD_ADDR 0x00100000

// Must be implemented by you: return pointer to kernel symbol, or NULL
extern void* klookup(const char* name);

// Load and relocate ET_REL ELF object
void* elf_load(void* file)
{
    Elf32_Ehdr* eh = (Elf32_Ehdr*)file;

    // Minimal validation
    if (eh->e_ident[0] != 0x7F || eh->e_ident[1] != 'E' ||
        eh->e_ident[2] != 'L'  || eh->e_ident[3] != 'F')
        return NULL;

    if (eh->e_type != ET_REL || eh->e_machine != EM_386)
        return NULL;

    Elf32_Shdr* sh = (Elf32_Shdr*)((uint8_t*)file + eh->e_shoff);

    // We need pointers to text/data/bss
    uint32_t text_addr = MODULE_LOAD_ADDR;
    uint32_t data_addr = 0;
    uint32_t bss_addr  = 0;

    // Needed for relocations
    Elf32_Shdr* symtab = NULL;
    Elf32_Shdr* strtab = NULL;

    // 1. Identify symtab/strtab first
    for (int i = 0; i < eh->e_shnum; i++) {
        if (sh[i].sh_type == SHT_SYMTAB) symtab = &sh[i];
        if (sh[i].sh_type == SHT_STRTAB && i != eh->e_shstrndx)
            strtab = &sh[i];
    }

    if (!symtab || !strtab)
        return NULL;

    uint8_t* str = (uint8_t*)file + strtab->sh_offset;
    Elf32_Sym* syms = (Elf32_Sym*)((uint8_t*)file + symtab->sh_offset);

    int symcount = symtab->sh_size / sizeof(Elf32_Sym);

    // 2. Copy PROGBITS and NOBITS sections
    uint32_t load_ptr = MODULE_LOAD_ADDR;

    for (int i = 0; i < eh->e_shnum; i++) {
        if (sh[i].sh_type == SHT_PROGBITS) {
            memcpy((void*)load_ptr,
                   (uint8_t*)file + sh[i].sh_offset,
                   sh[i].sh_size);

            sh[i].sh_addr = load_ptr;
            load_ptr += sh[i].sh_size;
        }
        else if (sh[i].sh_type == SHT_NOBITS) { // .bss
            memset((void*)load_ptr, 0, sh[i].sh_size);
            sh[i].sh_addr = load_ptr;
            load_ptr += sh[i].sh_size;
        }
    }

    // 3. Apply relocations
    for (int i = 0; i < eh->e_shnum; i++) {
        if (sh[i].sh_type != SHT_REL) continue;

        Elf32_Rel* rel = (Elf32_Rel*)((uint8_t*)file + sh[i].sh_offset);
        int rel_count = sh[i].sh_size / sizeof(Elf32_Rel);

        Elf32_Shdr* target = &sh[ sh[i].sh_info ];
        uint8_t* target_base = (uint8_t*)target->sh_addr;

        for (int r = 0; r < rel_count; r++) {
            uint32_t offset = rel[r].r_offset;
            uint32_t* patch = (uint32_t*)(target_base + offset);
            uint32_t info = rel[r].r_info;
            uint32_t type = ELF32_R_TYPE(info);
            uint32_t sym  = ELF32_R_SYM(info);

            Elf32_Sym* s = &syms[sym];
            const char* name = (const char*)(str + s->st_name);

            uint32_t S = 0;

            if (s->st_shndx == 0) {
                // undefined symbol → resolve from kernel
                void* addr = klookup(name);
                if (!addr) {
                    printf("Unresolved symbol: %s\n", name);
                    return NULL;
                }
                S = (uint32_t)addr;
            } else {
                // internal symbol
                Elf32_Shdr* sec = &sh[s->st_shndx];
                S = sec->sh_addr + s->st_value;
            }

            uint32_t A = *patch;

            switch (type) {
                case R_386_32:
                    *patch = S + A;
                    break;

                case R_386_PC32:
                    *patch = (S + A) - (uint32_t)patch;
                    break;

                default:
                    return NULL;
            }
        }
    }

    // 4. Find entry symbol: _start
    for (int i = 0; i < symcount; i++) {
        const char* name = (const char*)(str + syms[i].st_name);
        if (strcmp(name, "_start") == 0) {
            Elf32_Sym* s = &syms[i];
            Elf32_Shdr* sec = &sh[s->st_shndx];
            return (void*)(sec->sh_addr + s->st_value);
        }
    }

    return NULL; // no entry symbol
}
