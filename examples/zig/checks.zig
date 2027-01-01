const std = @import("std");

fn Impl(comptime dcp: type) type {
    return struct {
        const phrase = "compression primitives";

fn fail(message: []const u8) noreturn {
    std.debug.print("FAIL: {s}\n", .{message});
    std.process.exit(1);
}

fn expectOk(status: dcp.DCP_Status, what: []const u8) void {
    if (status != dcp.DCP_OK) {
        std.debug.print("FAIL: {s}\n", .{what});
        std.process.exit(1);
    }
}

fn huffmanEncode(input: []const u8, encoded: []u8) usize {
    var in_stream: ?*dcp.DCP_BitInput = null;
    var out_stream: ?*dcp.DCP_BitOutput = null;
    expectOk(dcp.DCP_CreateByteArrayBitInput(&in_stream, input.ptr, input.len), "create bit input");
    expectOk(dcp.DCP_CreateByteArrayBitOutput(&out_stream, null), "create bit output");
    defer dcp.DCP_DestroyBitInput(in_stream);
    defer dcp.DCP_DestroyBitOutput(out_stream);

    expectOk(dcp.DCP_HuffmanEncode(out_stream, in_stream, input.len), "HuffmanEncode");
    expectOk(dcp.DCP_BitOutputFlushBits(out_stream), "flush encoded bits");
    const size = dcp.DCP_BitOutputSize(out_stream);
    if (size > encoded.len) fail("encoding larger than supplied buffer");
    const data = dcp.DCP_BitOutputData(out_stream);
    var i: usize = 0;
    while (i < size) : (i += 1) {
        encoded[i] = data[i];
    }
    return size;
}

fn huffmanDecode(encoded: []const u8, decoded: []u8, expected_len: usize) usize {
    var in_stream: ?*dcp.DCP_BitInput = null;
    var out_stream: ?*dcp.DCP_BitOutput = null;
    expectOk(dcp.DCP_CreateByteArrayBitInput(&in_stream, encoded.ptr, encoded.len), "create encoded input");
    expectOk(dcp.DCP_CreateByteArrayBitOutput(&out_stream, null), "create decode output");
    defer dcp.DCP_DestroyBitInput(in_stream);
    defer dcp.DCP_DestroyBitOutput(out_stream);

    expectOk(dcp.DCP_HuffmanDecode(in_stream, out_stream, expected_len), "HuffmanDecode");
    expectOk(dcp.DCP_BitOutputFlushBits(out_stream), "flush decoded bits");
    const size = dcp.DCP_BitOutputSize(out_stream);
    if (size != expected_len) fail("decoded size mismatch");
    if (size > decoded.len) fail("decoded data larger than supplied buffer");
    const data = dcp.DCP_BitOutputData(out_stream);
    var i: usize = 0;
    while (i < size) : (i += 1) {
        decoded[i] = data[i];
    }
    return size;
}

fn testEliasGammaSize() void {
    var bits: dcp.dcpU32 = 0;
    expectOk(dcp.DCP_EliasGammaSize(42, &bits), "EliasGammaSize(42)");
    if (bits != 11) fail("EliasGammaSize(42) expected 11 bits");
}

fn testEliasGammaGolden() void {
    var out_stream: ?*dcp.DCP_BitOutput = null;
    expectOk(dcp.DCP_CreateByteArrayBitOutput(&out_stream, null), "create gamma output");
    defer dcp.DCP_DestroyBitOutput(out_stream);

    expectOk(dcp.DCP_EliasGammaWrite(out_stream, 3), "EliasGammaWrite(3)");
    expectOk(dcp.DCP_BitOutputFlushBits(out_stream), "flush gamma bits");
    const size = dcp.DCP_BitOutputSize(out_stream);
    if (size != 1) fail("elias_gamma 3 expected one output byte");
    const data = dcp.DCP_BitOutputData(out_stream);
    if (data[0] != 0x20) fail("elias_gamma 3 golden bits 00100 mismatch");

    var in_stream: ?*dcp.DCP_BitInput = null;
    expectOk(dcp.DCP_CreateByteArrayBitInput(&in_stream, data, size), "create gamma input");
    defer dcp.DCP_DestroyBitInput(in_stream);
    var value: dcp.dcpU64 = 0;
    expectOk(dcp.DCP_EliasGammaRead(in_stream, &value), "EliasGammaRead");
    if (value != 3) fail("elias_gamma 3 decode mismatch");
}

fn testHuffmanFixture() void {
    const ab = [_]u8{ 'A', 'B' };
    const expected = [_]u8{ 0x90, 0x48, 0x48 };
    var encoded: [16]u8 = undefined;
    var decoded: [16]u8 = undefined;

    const encoded_len = huffmanEncode(ab[0..], encoded[0..]);
    if (encoded_len != expected.len) fail("huffman fixture 4142 encoded length");
    if (!std.mem.eql(u8, encoded[0..encoded_len], expected[0..])) {
        fail("huffman fixture 4142 encoded bytes");
    }

    const decoded_len = huffmanDecode(expected[0..], decoded[0..], ab.len);
    if (decoded_len != ab.len) fail("huffman fixture 4142 decoded length");
    if (!std.mem.eql(u8, decoded[0..decoded_len], ab[0..])) {
        fail("huffman fixture 4142 decoded bytes");
    }
}

fn testHuffmanPhrase() void {
    const expected = [_]u8{
        0xf3, 0x71, 0xd0, 0xdf, 0x38, 0x1c, 0xb9, 0xda, 0x20,
        0x31, 0x9c, 0xf3, 0x29, 0xb4, 0xd3, 0x33, 0xa9, 0xe5,
        0xbc, 0x84, 0x93, 0xfb, 0xc7, 0xc6, 0x50,
    };
    var encoded: [64]u8 = undefined;
    var decoded: [64]u8 = undefined;

    const encoded_len = huffmanEncode(phrase, encoded[0..]);
    if (encoded_len != 25) {
        std.debug.print("FAIL: huffman phrase encoded size {d}, expected 25\n", .{encoded_len});
        std.process.exit(1);
    }
    if (!std.mem.eql(u8, encoded[0..encoded_len], expected[0..])) {
        fail("huffman phrase golden bytes");
    }

    const decoded_len = huffmanDecode(encoded[0..encoded_len], decoded[0..], phrase.len);
    if (decoded_len != phrase.len) fail("huffman phrase decoded length");
    if (!std.mem.eql(u8, decoded[0..decoded_len], phrase)) {
        fail("huffman phrase roundtrip mismatch");
    }

    std.debug.print("zig integration OK: huffman {d} -> {d} bytes, fixture vectors OK\n", .{ phrase.len, encoded_len });
}

fn runAll() void {
    testEliasGammaSize();
    testEliasGammaGolden();
    testHuffmanFixture();
    testHuffmanPhrase();
}
    };
}

pub fn run(comptime dcp: type) void {
    Impl(dcp).runAll();
}
