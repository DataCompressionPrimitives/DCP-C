import DCP

var bits: dcpU32 = 0
if DCP_EliasGammaSize(42, &bits) != DCP_OK {
    fatalError("DCP_EliasGammaSize failed")
}
if bits != 11 {
    fatalError("unexpected EliasGamma size")
}
print("swift smoke OK")
