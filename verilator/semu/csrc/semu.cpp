#include <stdint.h>
#include <cstdio>
#include <fstream>
#include <utility>
uint8_t pc = 0;
uint8_t ram[4];
uint8_t rom[256];
const uint8_t IN = 9;

bool init_rom(const char *path)
{
    std::ifstream fin(path);
    if (!fin)
        return false;
    unsigned v;
    int i = 0;
    while (i < 256 && fin >> std::hex >> v)
        rom[i++] = v;
    return true;
}

uint8_t get_pos(uint8_t sour, int sta, int end)
{
    if (sta > end)
        std::swap(sta, end);
    sour = sour >> sta;
    for (int i = end - sta + 1; i < 8; i++)
    {
        sour = sour & ~(1U << i);
    }
    return sour;
}

void cycle_emu()
{
    uint8_t cmd = rom[pc];
    switch (cmd >> 6)
    {
    case 0b00:
        // add
        // std::printf("add pos %d, %d to %d : ", get_pos(cmd, 2, 3), get_pos(cmd, 0, 1), get_pos(cmd, 4, 5));
        // std::printf("%d + %d \n", ram[get_pos(cmd, 2, 3)], ram[get_pos(cmd, 0, 1)]);
        ram[get_pos(cmd, 4, 5)] = ram[get_pos(cmd, 2, 3)] + ram[get_pos(cmd, 0, 1)];
        break;
    case 0b10:
        ram[get_pos(cmd, 4, 5)] = get_pos(cmd, 0, 1) << get_pos(cmd, 2, 3);
        break;
    case 0b01: // io
        if (get_pos(cmd, 3, 3) == 1)
        {
            if (get_pos(cmd, 0, 2) == 0)
            {
                ram[get_pos(cmd, 4, 5)] = IN;
            }
        }
        break;
    case 0b11:
        if (ram[0] != ram[get_pos(cmd, 1, 0)])
        {
            int off = get_pos(cmd, 2, 5);
            off = (off < 0b1000) ? off : off - 0b10000;
            // printf("off: %d \n", off);
            pc = pc + off;
        }
        return;
    }

    pc++;
}

bool check_regs(uint8_t dut_reg[])
{
    // std::printf("pc: %d ", pc);
    for (int i = 0; i < 4; i++)
    {
        // std::printf("%d %d | ", dut_reg[i], ram[i]);
        if (dut_reg[i] != ram[i])
        {
            std::printf("Dismatch at ram[%d] at pc %d \n", i, pc);
            std::printf("Expected %d, got %d \n", ram[i], dut_reg[i]);
            return false;
        }
    }
    // std::printf("\n");
    return true;
}