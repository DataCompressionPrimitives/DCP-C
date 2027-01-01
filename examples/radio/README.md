# Radio examples

Files:
- `radio.c`: factorized and semantic RVQ, progressive RVQ prefixes, sinusoidal vocoder, APRS Base-91, FT8 CRC/LDPC and LT fountain coding.
- `shdict.c`: shared-dictionary telemetry with dcz and dcb over a fixed synthetic baseline.

Both examples are self-contained and need no external input. Build from the repository root:

```sh
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/radio/radio.c build-gcc/libdcp.a -o build-agent-ex2/radio
gcc -std=c89 -pedantic-errors -Wall -Wextra -Iinclude examples/radio/shdict.c build-gcc/libdcp.a -o build-agent-ex2/shdict
```
