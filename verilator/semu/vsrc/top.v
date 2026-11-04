module top(
    input clk,
    input rst,
    output reg [7:0] res,
    output reg [7:0] seg0,
    output reg [7:0] seg1,
    output reg [7:0] seg2
);
    wire [7:0] out;
    reg  [7:0] dsp;
    wire [7:0] in = 8'b0; // no switch bound for now
    wire io;
    wire [2:0] idx;
    scpu my_cpu (clk, rst, in, io, idx, out);
    bcd7seg my_seg(dsp, seg0, seg1, seg2);
    assign res = dsp;
    always @(posedge clk) begin
        if (!io) begin
            dsp <= out;
        end
    end
endmodule


module scpu(
    input clk,
    input rst,
    input    [7:0] in,
    output reg io,
    output reg [2:0] idx,
    output reg [7:0] out
);
    reg write_en;
    reg [1:0] waddr, raddr0, raddr1;
    reg [7:0] ram_inp;
    wire [7:0] ram_data0, ram_data1;
    reg [7:0] pc;
    wire [7:0] ins;

    RAM my_ram (clk, rst, write_en, waddr, raddr0, raddr1, ram_inp, ram_data0, ram_data1);
    ROM my_rom (pc, ins);

    always @(*) begin
        // Default value to prevent latch
        raddr0 = 2'b0;
        raddr1 = 2'b0;
        waddr = 2'b0;
        io = 1;       // not an io instruction by default
        write_en = 0;
        ram_inp = 8'b0;
        out = 8'b0;
        idx = 3'b0;
        case (ins[7:6])
            2'b00: begin // add
                raddr0 = ins[3:2];
                raddr1 = ins[1:0];
                waddr = ins[5:4];
                write_en = 1;
                ram_inp = ram_data0 + ram_data1;
            end
            2'b10: begin // li
                waddr = ins[5:4];
                write_en = 1;
                ram_inp = {6'b0, ins[1:0]} << {ins[3:2], 1'b0};
            end
            2'b01: begin // io
                io = ins[3];
                raddr0 = ins[5:4];
                waddr = ins[5:4];
                write_en = ins[3]; // ins[3]=1: input  (reg <- switches)
                ram_inp = in;
                out = ram_data0;  // ins[3]=0: output (reg -> display)
                idx = ins[2:0];
            end
            2'b11: begin // jump
                raddr0 = 2'b0;
                raddr1 = ins[1:0];
            end
        endcase
    end

    always @(posedge clk, posedge rst) begin
        if (rst) begin
            pc <= 8'b0;
        end else if (ins[7:6] == 2'b11 && ram_data0 != ram_data1) begin
            pc <= pc + {{4{ins[5]}}, ins[5:2]};
        end else begin
            pc <= pc + 8'b1;
        end
    end

endmodule
