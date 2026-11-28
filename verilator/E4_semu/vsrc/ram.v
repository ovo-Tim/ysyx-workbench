module RAM (
    input clk,
    input rst,
    input write_en,
    input [1:0] waddr, raddr0, raddr1,
    input [7:0] inp,
    output [7:0] data0, data1
);
    integer i;
    parameter WIDTH = 8;
    parameter ENTRY = 4;
    reg [WIDTH - 1:0] regs [ENTRY - 1:0]; // 4 8bit reg
    assign data0 = regs[raddr0];
    assign data1 = regs[raddr1];
    always @(posedge clk, posedge rst) begin
        if (rst) begin
            for (i = 0; i < ENTRY; i = i + 1) begin
                regs[i] <= 0;
            end
        end else if (write_en) begin
            regs[waddr] <= inp;
        end
    end

endmodule
