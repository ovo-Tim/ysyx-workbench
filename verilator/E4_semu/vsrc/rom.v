module ROM (
    input [7:0] addr,
    output [7:0] data
);
    reg [7:0] rom_data [255:0]; // 8bit x 8bit 2D array
    initial begin
        $readmemh("semu/resource/rom.txt", rom_data);
    end

    assign data = rom_data[addr];
endmodule
