// Black-box test harness for csrc/emu.cpp. The emulator source is linked
// unmodified; this file only declares its globals/functions.
//
// Build (from the repo root or csrc/):
//   g++ -std=c++17 -O0 -g -Wall -Wextra -o test_emu test_emu.cpp emu.cpp
// Run:
//   ./test_emu            # finds program.hex / addi_neg.hex in cwd or csrc/
//   ./test_emu <hex-file>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>

extern uint32_t pc;
extern uint32_t gpr[32];
extern uint32_t rom[1024];
extern uint8_t ram[1024];  // byte-addressed memory

bool init_rom(const char* path);
uint32_t sign_fix(uint32_t sour, int len);
uint32_t get_pos(uint32_t sour, int sta, int end);
void op_imm(uint32_t cmd);
void cycle_emu();

static int total, fails;

static void reset() {
  pc = 0;
  std::memset(gpr, 0, sizeof gpr);
  std::memset(ram, 0, sizeof ram);
  std::memset(rom, 0, sizeof rom);
}

static void expect(const char* what, uint32_t want, uint32_t got) {
  ++total;
  bool ok = want == got;
  if (!ok) ++fails;
  std::printf("  [%s] %-46s want=0x%08x got=0x%08x\n", ok ? "PASS" : "FAIL",
              what, want, got);
}

static void expect_true(const char* what, bool ok) {
  ++total;
  if (!ok) ++fails;
  std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
}

static void poke32(uint32_t addr, uint32_t val) {
  for (int i = 0; i < 4; i++) ram[addr + i] = (uint8_t)(val >> (8 * i));
}

static const char* pick_file(const char* in_cwd, const char* in_root) {
  std::ifstream f(in_cwd);
  if (f) return in_cwd;
  std::ifstream g(in_root);
  if (g) return in_root;
  return in_cwd;
}

static const char* pick_program(int argc, char** argv) {
  if (argc > 1) return argv[1];
  return pick_file("program.hex", "csrc/program.hex");
}

int main(int argc, char** argv) {
  const char* prog = pick_program(argc, argv);
  const char* neg = pick_file("addi_neg.hex", "csrc/addi_neg.hex");
  const char* alu = pick_file("add_lui.hex", "csrc/add_lui.hex");
  const char* mem = pick_file("mem.hex", "csrc/mem.hex");

  std::printf("== 1. init_rom ==\n");
  reset();
  expect_true("missing file -> false", !init_rom("does_not_exist.hex"));
  expect_true("program image -> true", init_rom(prog));
  const uint32_t words[6] = {0x01400513, 0x010000e7, 0x00c000e7,
                             0x00c00067, 0x00a50513, 0x00008067};
  for (int i = 0; i < 6; i++) {
    char label[64];
    std::snprintf(label, sizeof label, "rom[%d] == program word", i);
    expect(label, words[i], rom[i]);
  }

  std::printf("== 2. field decode of 0x01400513 (addi a0,zero,20) ==\n");
  expect("opcode  cmd[6:0]", 0x13, get_pos(0x01400513, 0, 6));
  expect("rd      cmd[11:7]", 10, get_pos(0x01400513, 7, 11));
  expect("funct3  cmd[14:12]", 0, get_pos(0x01400513, 12, 14));
  expect("rs1     cmd[19:15]", 0, get_pos(0x01400513, 15, 19));
  expect("imm     cmd[31:20]", 0x14, get_pos(0x01400513, 20, 31));

  std::printf("== 3. sign_fix ==\n");
  expect("sign_fix(0x000,12)", 0x00000000, sign_fix(0x000, 12));
  expect("sign_fix(0x7ff,12)", 0x000007ff, sign_fix(0x7ff, 12));
  expect("sign_fix(0x800,12)", 0xfffff800, sign_fix(0x800, 12));
  expect("sign_fix(0xfff,12)", 0xffffffff, sign_fix(0xfff, 12));

  std::printf("== 4. op_imm ==\n");
  reset();
  gpr[10] = 20;
  op_imm(0x00a50513);  // addi a0,a0,10
  expect("addi a0,a0,10 -> a0", 30, gpr[10]);
  reset();
  op_imm(0xfff00513);  // addi a0,zero,-1
  expect("addi a0,zero,-1 -> a0", 0xffffffff, gpr[10]);

  std::printf("== 5. pc advance on non-jump instruction ==\n");
  reset();
  init_rom(prog);
  cycle_emu();  // addi at 0x0
  expect("pc after one addi (RISC-V: +4)", 4, pc);
  expect("a0 after one addi", 20, gpr[10]);

  std::printf("== 6. given program, 8 cycles ==\n");
  reset();
  init_rom(prog);
  for (int i = 0; i < 8; i++) {
    std::printf("    cyc %d: pc=0x%08x instr=0x%08x a0=%u\n", i, pc,
                rom[pc >> 2], gpr[10]);
    cycle_emu();
  }
  expect("final pc (RISC-V: halt loop at 0x0c)", 0x0c, pc);
  expect("final a0 (RISC-V: 20+10)", 30, gpr[10]);

  std::printf("== 7. jalr a0-free path: execute the 0x4 instruction ==\n");
  reset();
  init_rom(prog);
  pc = 4;
  cycle_emu();  // jalr ra,16(zero)
  expect("jalr ra,16(zero) -> pc (RISC-V: 0x10)", 0x10, pc);
  expect("jalr ra,16(zero) -> ra", 8, gpr[1]);

  std::printf("== 8. jal control-flow ==\n");
  reset();
  rom[0] = 0x008000ef;  // jal ra,+8
  cycle_emu();
  expect("jal ra,+8 -> pc", 8, pc);
  expect("jal ra,+8 -> ra", 4, gpr[1]);

  reset();
  pc = 0x100;
  rom[0x40] = 0xffdff0ef;  // jal ra,-4
  cycle_emu();
  expect("jal ra,-4 -> pc", 0xfc, pc);
  expect("jal ra,-4 -> ra", 0x104, gpr[1]);

  reset();
  rom[0] = 0x000800ef;  // jal ra,+0x80000
  cycle_emu();
  expect("jal ra,+0x80000 -> pc", 0x80000, pc);
  expect("jal ra,+0x80000 -> ra", 4, gpr[1]);

  reset();
  pc = 0xffc;  // last rom word, keeps fetch in bounds
  rom[1023] = 0x800000ef;  // jal ra,-0x100000
  cycle_emu();
  expect("jal ra,-0x100000 -> pc", 0xfff00ffc, pc);
  expect("jal ra,-0x100000 -> ra", 0x1000, gpr[1]);

  std::printf("== 9. jalr base operand: gpr or ram? ==\n");
  reset();
  gpr[5] = 0x20;
  ram[5] = 0x40;
  pc = 0x100;
  rom[0x40] = 0x00028067;  // jalr zero,0(x5)
  cycle_emu();
  expect("jalr zero,0(x5): gpr[5]=0x20, ram[5]=0x40", 0x20, pc);

  std::printf("== 10. x0 must stay hardwired zero ==\n");
  reset();
  pc = 0;
  rom[0] = 0x01000067;  // jalr zero,16(zero)
  cycle_emu();
  expect("jalr zero,16(zero) leaves x0", 0, gpr[0]);
  reset();
  op_imm(0x00500013);  // addi zero,zero,5
  expect("addi zero,zero,5 leaves x0", 0, gpr[0]);

  std::printf("== 11. addi with negative immediates (executed) ==\n");
  reset();
  expect_true("negative-immediate image -> true", init_rom(neg));
  for (int i = 0; i < 12; i++) {
    std::printf("    pc=0x%08x instr=0x%08x\n", pc, rom[pc >> 2]);
    cycle_emu();
  }
  expect("addi x1,x0,-1", 0xffffffff, gpr[1]);
  expect("addi x2,x0,-2", 0xfffffffe, gpr[2]);
  expect("addi x3,x0,-2048 (imm min)", 0xfffff800, gpr[3]);
  expect("addi x4,x0,+2047 (no extension)", 0x000007ff, gpr[4]);
  expect("addi x5,x0,-2047", 0xfffff801, gpr[5]);
  expect("addi x6,x1,-1 (reg + neg imm)", 0xfffffffe, gpr[6]);
  expect("addi x7,x4,-1 (pos + neg imm)", 0x000007fe, gpr[7]);
  expect("addi x8,x3,+1 (imm min + 1)", 0xfffff801, gpr[8]);
  expect("addi x0,x0,-1 leaves x0", 0, gpr[0]);
  expect("addi x9,x9,-1 (x9 was 0)", 0xffffffff, gpr[9]);
  expect("addi x10,x0,-1365", 0xfffffaab, gpr[10]);
  expect("pc after 12 instructions (halt at 0x2c)", 0x2c, pc);

  std::printf("== 12. add (R-type) and lui (U-type) ==\n");
  reset();
  expect_true("add/lui image -> true", init_rom(alu));
  for (int i = 0; i < 18; i++) {
    std::printf("    pc=0x%08x instr=0x%08x\n", pc, rom[pc >> 2]);
    cycle_emu();
  }
  expect("addi x1,x0,20", 0x00000014, gpr[1]);
  expect("addi x2,x0,22", 0x00000016, gpr[2]);
  expect("add x3,x1,x2", 0x0000002a, gpr[3]);
  expect("add x4,x1,x1", 0x00000028, gpr[4]);
  expect("lui x5,0x12345", 0x12345000, gpr[5]);
  expect("add x8 = -1 + 2 (wrap)", 0x00000001, gpr[8]);
  expect("add x9 = -1 + -1", 0xfffffffe, gpr[9]);
  expect("lui x10,0xfffff", 0xfffff000, gpr[10]);
  expect("lui+addi x11 = 0xfffff7ff", 0xfffff7ff, gpr[11]);
  expect("lui x12,0x80000", 0x80000000, gpr[12]);
  expect("add x13 = 0x80000000 + 20", 0x80000014, gpr[13]);
  expect("add x15 = -2048 + -2048", 0xfffff000, gpr[15]);
  expect("lui/add with rd=x0 leave x0", 0, gpr[0]);
  expect("add x16,x0,x3", 0x0000002a, gpr[16]);
  expect("pc after 18 instructions", 0x48, pc);

  std::printf("== 13. lw/lbu/sw/sb: byte-addressed memory at a=0x100 ==\n");
  reset();
  poke32(0x100, 0x12345678);  // M[a]
  poke32(0x108, 0xaabbccdd);  // M[a+8]
  poke32(0x0fc, 0x11223344);  // M[a-4]
  expect_true("memory image -> true", init_rom(mem));
  for (int i = 0; i < 28; i++) {
    std::printf("    pc=0x%08x instr=0x%08x\n", pc, rom[pc >> 2]);
    cycle_emu();
  }
  expect("addi x1,x0,0x100 (a)", 0x00000100, gpr[1]);
  expect("lw x2,0(a)", 0x12345678, gpr[2]);
  expect("lbu x3,0(a)", 0x00000078, gpr[3]);
  expect("lbu x4,1(a)", 0x00000056, gpr[4]);
  expect("lbu x5,2(a)", 0x00000034, gpr[5]);
  expect("lbu x6,3(a)", 0x00000012, gpr[6]);
  expect("lui+add -> x7 = 0x12345678", 0x12345678, gpr[7]);
  expect("addi x8 = 0x678", 0x00000678, gpr[8]);
  expect("sw x7,4(a); lw x9,4(a)", 0x12345678, gpr[9]);
  expect("lbu x10,4(a) (sw byte 0)", 0x00000078, gpr[10]);
  expect("lbu x11,5(a) (sw byte 1)", 0x00000056, gpr[11]);
  expect("lbu x12,6(a) (sw byte 2)", 0x00000034, gpr[12]);
  expect("lbu x13,7(a) (sw byte 3)", 0x00000012, gpr[13]);
  expect("lbu x14,8(a) before sb", 0x000000dd, gpr[14]);
  expect("sb x7,8(a); lw x15,8(a)", 0xaabbcc78, gpr[15]);
  expect("lbu x16,8(a) after sb", 0x00000078, gpr[16]);
  expect("lbu x17,9(a) after sb (untouched)", 0x000000cc, gpr[17]);
  expect("lbu x18,11(a) after sb (untouched)", 0x000000aa, gpr[18]);
  expect("sw x7,36(a); lw x19,36(a)", 0x12345678, gpr[19]);
  expect("lw x20,-4(a)", 0x11223344, gpr[20]);
  expect("lbu x21,-4(a)", 0x00000044, gpr[21]);
  expect("sb x7,-4(a); lw x22,-4(a)", 0x11223378, gpr[22]);
  expect("lbu x23,-1(a) after sb", 0x00000011, gpr[23]);
  expect("pc after 28 instructions", 0x00000070, pc);

  std::printf("\n%d checks, %d failed\n", total, fails);
  return fails ? 1 : 0;
}
