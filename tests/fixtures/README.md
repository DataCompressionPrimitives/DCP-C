# DCP-C shared golden fixtures

These files are the C-side fixture corpus shared with the language ports. The vectors are
newline-delimited ASCII records so they can be read by C89 tests and scripts alike.

- `bytes.hex`: byte arrays in hex (one vector per line)
- `strings.txt`: UTF-8 text vectors (one per line)
- `golden.txt`: algorithm = input -> encoded bit string vectors
