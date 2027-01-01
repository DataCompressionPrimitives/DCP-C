const dcp = @import("dcp.zig");
const checks = @import("checks.zig");

pub fn main() void {
    checks.run(dcp);
}
