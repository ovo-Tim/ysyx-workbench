#include <stdint.h>

#include <cstdio>
#include <fstream>
#include <utility>

uint32_t pc = 0;
uint32_t gpr[32];
uint32_t ram[1024], rom[1024];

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

void op_imm(uint32_t cmd) {
    // I type
    uint32_t rd = get_pos(cmd, 7, 11);
    uint32_t vrs1 = gpr[get_pos(cmd, 15, 19)];
    uint32_t imm = sign_fix(get_pos(cmd, 20, 31), 12);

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
        default:
            pc += 4;
            printf("Unhandled op at pc %i \n", pc);
            break;
    }
}