# JSON (RFC 8259)
This is an implementation to a parser/generator. 

## Macros
- JSON_MAX_STRING_LEN (default: 128): Maximum string value length.
- JSON\_DOUBLE\_EPSILON (default: 0.0001): e used to compare double.

## Building

```bash
cmake -B build && \
    cmake --build build && \
    ctest --test-dir build
```






