#include <stdint.h>

#include <cstdio>
#include <fstream>
#include <utility>

#define ITypInit                               \
    uint32_t rd = get_pos(cmd, 7, 11);         \
    uint32_t vrs1 = gpr[get_pos(cmd, 15, 19)]; \
    uint32_t imm = sign_fix(get_pos(cmd, 20, 31), 12)

uint32_t pc = 0;
uint32_t gpr[32];
uint32_t rom[1024];
uint8_t ram[1024];

bool init_rom(const char* path) {
    std::ifstream fin(path);
    if (!fin) return false;
    unsigned v;
    int i = 0;
    while (i < 256 && fin >> std::hex >> v) rom[i++] = v;
    return true;
}

uint32_t sign_fix(uint32_t sour, int len) {
    if (sour & (1U << (len - 1))) {
        uint32_t mask = (~0U) << len;
        return sour | mask;
    }
    return sour;
}

uint32_t get_pos(uint32_t sour, int sta, int end) {
    if (sta > end) std::swap(sta, end);
    sour = sour >> sta;
    for (int i = end - sta + 1; i < 32; i++) {
        sour = sour & ~(1U << i);
    }
    return sour;
}

void wri_gpr(uint32_t addr, uint32_t val) {
    if (addr) {
        gpr[addr] = val;
    }
}

uint32_t read_ram(uint32_t addr, int byte_len) {
    uint32_t val = 0;
    for (int i = 0; i < byte_len; i++) {
        val |= ram[addr + i] << i * 8;
    }
    return val;
}

void wri_ram(uint32_t addr, uint32_t data, int byte_len) {
    for (int i = 0; i < byte_len; i++) {
        ram[addr + i] = get_pos(data, i * 8, i * 8 + 7);
    }
}

void op_imm(uint32_t cmd) {
    // I type
    ITypInit;

    switch (get_pos(cmd, 12, 14))  // funct3
    {
        case 0x0:  // addi
            wri_gpr(rd, vrs1 + imm);
            break;
        default:
            printf("Unhandled op at pc %i \n", pc);
            break;
    }

    pc += 4;
}

void op_gpr(uint32_t cmd) {
    // R type
    uint32_t rd = get_pos(cmd, 7, 11);
    uint32_t vrs1 = gpr[get_pos(cmd, 15, 19)],
             vrs2 = gpr[get_pos(cmd, 20, 24)];
    uint32_t funct7 = get_pos(cmd, 25, 31);
    switch (get_pos(cmd, 12, 14)) {
        case 0x0:  // add sub
            wri_gpr(rd, vrs1 + (funct7 ? -vrs2 : vrs2));
            break;

        default:
            printf("Unhandled op at pc %i \n", pc);
            break;
    }
    pc += 4;
}

void op_mem_load(uint32_t cmd) {
    ITypInit;
    uint32_t addr = vrs1 + imm;
    switch (get_pos(cmd, 12, 14)) {
        case 0x2:
            // lw
            wri_gpr(rd, read_ram(addr, 4));
            break;
        case 0x4:
            // lbu
            wri_gpr(rd, read_ram(addr, 1));
            break;
        default:
            break;
    }
    pc += 4;
}

void op_mem_store(uint32_t cmd) {
    // S type
    uint32_t imm =
        sign_fix(get_pos(cmd, 7, 11) | (get_pos(cmd, 25, 31) << 5), 12);
    uint32_t vrs1 = gpr[get_pos(cmd, 15, 19)];
    uint32_t vrs2 = gpr[get_pos(cmd, 20, 24)];
    switch (get_pos(cmd, 12, 14)) {
        case 0x2:  // sw
            wri_ram(vrs1 + imm, vrs2, 4);
            break;
        case 0x0:  // sb
            ram[vrs1 + imm] = get_pos(vrs2, 0, 7);
            break;
        default:
            break;
    }
    pc += 4;
}

void cycle_emu() {
    uint32_t cmd = rom[pc >> 2];
    switch (get_pos(cmd, 0, 6))  // opcode
    {
        case 0b0010011:  // op imm
            op_imm(cmd);
            break;
        case 0b1101111:  // jal
            wri_gpr(get_pos(cmd, 7, 11), pc + 4);
            pc += sign_fix((get_pos(cmd, 31, 31) << 20) +
                               (get_pos(cmd, 30, 21) << 1) +
                               (get_pos(cmd, 20, 20) << 11) +
                               (get_pos(cmd, 19, 12) << 12),
                           31 - 12 + 2);
            break;
        case 0b1100111:  // jalr
            wri_gpr(get_pos(cmd, 7, 11), pc + 4);
            pc = gpr[get_pos(cmd, 15, 19)] +
                 sign_fix(get_pos(cmd, 20, 31), 12);
            break;
        case 0b0110011:  // op gpr
            op_gpr(cmd);
            break;
        case 0b0110111:  // lui
            wri_gpr(get_pos(cmd, 7, 11), get_pos(cmd, 12, 31) << 12);
            pc += 4;
            break;
        case 0b0000011:  // op mem load
            op_mem_load(cmd);
            break;
        case 0b0100011:
            op_mem_store(cmd);
            break;
        case 0b1110011: {  // ebreak
            ITypInit;
            if (imm == 0x1) {
                printf("ebreak \n");
                return;
            }
            break;
        }
        default:
            pc += 4;
            printf("Unhandled op at pc %i \n", pc);
            break;
    }
}