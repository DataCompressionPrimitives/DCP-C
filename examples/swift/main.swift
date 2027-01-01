import DCP

func expectOK(_ status: DCP_Status, _ what: String) {
    if status != DCP_OK {
        fatalError("FAIL: \(what)")
    }
}

func huffmanEncode(_ input: [UInt8]) -> [UInt8] {
    var inputStream: OpaquePointer? = nil
    var outputStream: OpaquePointer? = nil
    defer {
        if inputStream != nil {
            DCP_DestroyBitInput(inputStream)
        }
        if outputStream != nil {
            DCP_DestroyBitOutput(outputStream)
        }
    }

    let inputStatus = input.withUnsafeBufferPointer { buffer in
        DCP_CreateByteArrayBitInput(&inputStream, buffer.baseAddress, buffer.count)
    }
    expectOK(inputStatus, "create bit input")
    expectOK(DCP_CreateByteArrayBitOutput(&outputStream, nil), "create bit output")
    expectOK(DCP_HuffmanEncode(outputStream, inputStream, input.count), "HuffmanEncode")
    expectOK(DCP_BitOutputFlushBits(outputStream), "flush encoded bits")

    let size = DCP_BitOutputSize(outputStream)
    var result = [UInt8](repeating: 0, count: size)
    if size > 0 {
        let data: UnsafePointer<UInt8> = DCP_BitOutputData(outputStream)
        for i in 0..<size {
            result[i] = data[i]
        }
    }
    return result
}

func huffmanDecode(_ encoded: [UInt8], expectedLength: Int) -> [UInt8] {
    var inputStream: OpaquePointer? = nil
    var outputStream: OpaquePointer? = nil
    defer {
        if inputStream != nil {
            DCP_DestroyBitInput(inputStream)
        }
        if outputStream != nil {
            DCP_DestroyBitOutput(outputStream)
        }
    }

    let inputStatus = encoded.withUnsafeBufferPointer { buffer in
        DCP_CreateByteArrayBitInput(&inputStream, buffer.baseAddress, buffer.count)
    }
    expectOK(inputStatus, "create encoded input")
    expectOK(DCP_CreateByteArrayBitOutput(&outputStream, nil), "create decode output")
    expectOK(DCP_HuffmanDecode(inputStream, outputStream, expectedLength), "HuffmanDecode")
    expectOK(DCP_BitOutputFlushBits(outputStream), "flush decoded bits")

    let size = DCP_BitOutputSize(outputStream)
    if size != expectedLength {
        fatalError("FAIL: decoded size \(size), expected \(expectedLength)")
    }
    var result = [UInt8](repeating: 0, count: size)
    if size > 0 {
        let data: UnsafePointer<UInt8> = DCP_BitOutputData(outputStream)
        for i in 0..<size {
            result[i] = data[i]
        }
    }
    return result
}

func testEliasGammaSize() {
    var bits: dcpU32 = 0
    expectOK(DCP_EliasGammaSize(42, &bits), "EliasGammaSize(42)")
    if bits != 11 {
        fatalError("FAIL: EliasGammaSize(42) = \(bits), expected 11")
    }
}

func testEliasGammaGolden() {
    var outputStream: OpaquePointer? = nil
    defer {
        if outputStream != nil {
            DCP_DestroyBitOutput(outputStream)
        }
    }

    expectOK(DCP_CreateByteArrayBitOutput(&outputStream, nil), "create gamma output")
    expectOK(DCP_EliasGammaWrite(outputStream, 3), "EliasGammaWrite(3)")
    expectOK(DCP_BitOutputFlushBits(outputStream), "flush gamma bits")
    let size = DCP_BitOutputSize(outputStream)
    if size != 1 {
        fatalError("FAIL: elias_gamma 3 expected one output byte, got \(size)")
    }
    let data: UnsafePointer<UInt8> = DCP_BitOutputData(outputStream)
    if data[0] != 0x20 {
        fatalError("FAIL: elias_gamma 3 golden bits 00100 mismatch")
    }

    var inputStream: OpaquePointer? = nil
    defer {
        if inputStream != nil {
            DCP_DestroyBitInput(inputStream)
        }
    }
    expectOK(DCP_CreateByteArrayBitInput(&inputStream, data, size), "create gamma input")
    var value: dcpU64 = 0
    expectOK(DCP_EliasGammaRead(inputStream, &value), "EliasGammaRead")
    if value != 3 {
        fatalError("FAIL: elias_gamma 3 decode = \(value), expected 3")
    }
}

func testHuffmanFixture() {
    let input: [UInt8] = [0x41, 0x42]
    let expected: [UInt8] = [0x90, 0x48, 0x48]
    let encoded = huffmanEncode(input)
    if encoded != expected {
        fatalError("FAIL: huffman fixture 4142 encoded bytes mismatch")
    }
    let decoded = huffmanDecode(expected, expectedLength: input.count)
    if decoded != input {
        fatalError("FAIL: huffman fixture 4142 decoded bytes mismatch")
    }
}

func testHuffmanPhrase() {
    let phrase: [UInt8] = Array("compression primitives".utf8)
    if phrase.count != 22 {
        fatalError("FAIL: phrase length \(phrase.count), expected 22")
    }
    let expected: [UInt8] = [
        0xf3, 0x71, 0xd0, 0xdf, 0x38, 0x1c, 0xb9, 0xda, 0x20,
        0x31, 0x9c, 0xf3, 0x29, 0xb4, 0xd3, 0x33, 0xa9, 0xe5,
        0xbc, 0x84, 0x93, 0xfb, 0xc7, 0xc6, 0x50,
    ]
    let encoded = huffmanEncode(phrase)
    if encoded.count != 25 {
        fatalError("FAIL: huffman phrase encoded size \(encoded.count), expected 25")
    }
    if encoded != expected {
        fatalError("FAIL: huffman phrase golden bytes mismatch")
    }
    let decoded = huffmanDecode(encoded, expectedLength: phrase.count)
    if decoded != phrase {
        fatalError("FAIL: huffman phrase roundtrip mismatch")
    }
    print("swift integration OK: huffman \(phrase.count) -> \(encoded.count) bytes, fixture vectors OK")
}

testEliasGammaSize()
testEliasGammaGolden()
testHuffmanFixture()
testHuffmanPhrase()
