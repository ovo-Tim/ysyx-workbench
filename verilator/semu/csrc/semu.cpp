#include <stdint.h>
#include <cstdio>
#include <utility>
uint8_t pc = 0;
uint8_t ram[4];
uint8_t rom[256];

uint8_t get_pos(uint8_t sour, int sta, int end)
{
    if (sta > end)
        std::swap(sta, end);
    sour = sour >> sta;
    for (int i = end - sta + 1; i < 8; i++)
    {
        sour = sour & (1U << i);
    }
    return sour;
}

void cycle()
{
    uint8_t cmd = rom[pc];
    switch (cmd >> 6)
    {
    case 0b00:
        // add
        rom[get_pos(cmd, 4, 5)] = rom[get_pos(cmd, 2, 3) + get_pos(cmd, 0, 1)];
        break;
    case 0b10:
        ram[get_pos(cmd, 4, 5)] = get_pos(cmd, 0, 1) << get_pos(cmd, 2, 3);
        break;
    case 0b11:
        if (ram[0] != ram[get_pos(cmd, 1, 0)])
        {
            pc = pc + ram[get_pos(cmd, 2, 5)];
        }
        return;
    }

    pc++;
}

bool check_regs(uint8_t dut_reg[])
{
    for (int i = 0; i < 4; i++)
    {
        if (dut_reg[i] != ram[i])
        {
            std::printf("Dismatch at ram[%d] at pc %d \n", i, pc);
            return false;
        }
    }
    return true;
}