#include "Vtop.h"
#include "Vtop___024root.h"
#include "verilated.h"
#include "semu.cpp"
#include <unistd.h>

void cycle_dut(Vtop *top)
{
  top->clk = 1;
  top->eval();
  top->clk = 0;
  top->eval();
}

void rst(Vtop *top)
{
  top->rst = 1;
  cycle_dut(top);
  top->rst = 0;
  top->eval();
}

int main(int argc, char **argv)
{
  VerilatedContext *contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  Vtop *top = new Vtop{contextp};
  rst(top);
  if (!init_rom("semu/resource/rom.txt"))
  {
    std::fprintf(stderr, "cannot open semu/resource/rom.txt (run from verilator/)\n");
    return 1;
  }
  while (!contextp->gotFinish())
  {
    cycle_dut(top);
    cycle_emu();
    uint8_t *dut_regs = &top->rootp->top__DOT__my_cpu__DOT__my_ram__DOT__regs[0];
    check_regs(dut_regs);
    // std::printf("%d \n", top->res);
    usleep(50 * 1000);
  }
  delete top;
  delete contextp;
  return 0;
}