const dcp = @cImport({
    @cInclude("dcp/dcp.h");
});
const checks = @import("checks.zig");

pub fn main() void {
    checks.run(dcp);
}
