# Changelog

All notable changes to DCP-C are documented in this file.

## 0.1.0

- Initial consumable release: `libdcp.a` for Unix/MinGW and `DCP.LIB` for Windows/DOS.
- C portability layer, status/allocator APIs and bit input/output streams with metrics.
- Fixed-width and variable-length integer primitives with golden-vector tests.
- Consumer examples for direct `-ldcp`, CMake `find_package(DCP)`, pkg-config and DOS linking.
- CTest suite, Doxygen configuration, libFuzzer harness and CI/CD workflows.
