
#include "Vexample.h"
#include "verilated.h"
#include "verilated_fst_c.h"  // Added for FST tracing

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

int main(int argc, char** argv) {
  VerilatedContext* contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);

  // Enable waveform tracing
  contextp->traceEverOn(true);
  Vexample* top = new Vexample{contextp};

  // Create and open FST waveform
  VerilatedFstC* tfp = new VerilatedFstC;
  top->trace(tfp, 99);
  tfp->open("obj_dir/wave.fst");

  // Set simulation limit
  const int MAX_CYCLES = 100;

  for (int cycle = 0;
       cycle < MAX_CYCLES && !contextp->gotFinish();
  cycle++) {

    int a = rand() & 1;
    int b = rand() & 1;

    top->a = a;
    top->b = b;

    top->eval();

    printf("a = %d, b = %d, f = %d\n",
           a, b, top->f);

    // Dump waveform at current simulation time
    tfp->dump(contextp->time());

    // Advance simulation time
    contextp->timeInc(1);
  }

  // Close waveform
  tfp->close();

  top->final();

  delete tfp;
  delete top;
  delete contextp;

  return 0;
}
