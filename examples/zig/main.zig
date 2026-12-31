const std = @import("std");
const dcp = @cImport({
    @cInclude("dcp/dcp.h");
});

pub fn main() void {
    var bits: dcp.dcpU32 = 0;
    if (dcp.DCP_EliasGammaSize(42, &bits) != dcp.DCP_OK) {
        std.process.exit(1);
    }
    if (bits != 11) {
        std.process.exit(1);
    }
}
