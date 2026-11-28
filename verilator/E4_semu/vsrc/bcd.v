module bcd7seg(
    input  [7:0] din,
    output [7:0] seg0,  // ones digit,     SEG0
    output [7:0] seg1,  // tens digit,     SEG1
    output [7:0] seg2   // hundreds digit, SEG2
);

// One digit of a common-anode 7-seg display, active low.
// seg[7:0] = {A, B, C, D, E, F, G, DP}, 0 lights the segment.
function [7:0] digit7seg;
    input [7:0] d;
    case (d)
        8'd0: digit7seg = 8'b00000011;
        8'd1: digit7seg = 8'b10011111;
        8'd2: digit7seg = 8'b00100101;
        8'd3: digit7seg = 8'b00001101;
        8'd4: digit7seg = 8'b10011001;
        8'd5: digit7seg = 8'b01001001;
        8'd6: digit7seg = 8'b01000001;
        8'd7: digit7seg = 8'b00011111;
        8'd8: digit7seg = 8'b00000001;
        8'd9: digit7seg = 8'b00001001;
        default: digit7seg = 8'b11111111; // blank
    endcase
endfunction

// 8-bit binary to 3-digit BCD (din = 0..255)
wire [7:0] ones     = din % 8'd10;
wire [7:0] tens     = (din / 8'd10) % 8'd10;
wire [7:0] hundreds = din / 8'd100;

assign seg0 = digit7seg(ones);
assign seg1 = digit7seg(tens);
assign seg2 = digit7seg(hundreds);

endmodule
