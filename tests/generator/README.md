# Compiler generator regression corpus

Run from the root of a built SPOC checkout with its standard libraries
installed. The runner requires Python 3 and the build tools used by SPOC.

```sh
python3 tests/generator/run.py
python3 tests/generator/run.py --output /tmp/spoc-before
```

The runner uses the architecture in `build/ARCH` or the explicit `--arch`
option. It uses `GNUMAKE` if set. The optional output directory must be empty.
Each executable has a timeout so a scheduling regression can fail the test
without hanging the run. The same cases can be run after installing either
process runtime.

| Fixture | Generator and compiler coverage |
| --- | --- |
| `values` | `VALOF` and multiple results, simultaneous assignment, arithmetic, conversion, `WHILE`, `IF`, and `CASE` |
| `arrays` | Open-array dimensions, array slices, indexed subarrays, constant arrays and counted byte strings, and `RETYPES` |
| `records` | Named and nested user data types, field offsets, and record copies |
| `protocols` | Tagged `CASE` input and counted payloads |
| `parallel` | Replicated `PAR`, channels, captured local state, channel `ALT`, guard priority, and disjoint array slices |
| `timers` | Direct timer reads and waits, `AFTER`, and a timed `ALT` |
| `fracmul` and `fracmul_overflow` | Fixed-point multiplication, ties-to-even rounding, and the overflow error for −1 × −1 |
| `intrinsics_bits` | MSB-first CRC updates, binary32 classification and unpacking, and normalization and rounding at exponent boundaries |
| `module_main` and `export_lib` | `#INCLUDE`, `#USE`, library archive and header generation, exported function calls, and an exported Occam procedure called through its generated C declaration |
| `c_interface` | `EXTERN_C` calls to a separate C object, including argument order, an open-array dimension, write-through of a slice, and a by-reference result |
| `bounds` and `conversion` | Runtime checks emitted for dynamic out-of-bounds indexing and narrowing conversion failures |
| `reject/` | Syntax, undefined names, assignment types, channel protocols, constant bounds, and overlapping array use in replicated `PAR` |
| Round trip and tree dump | Recompile and run the Occam emitted for `values`. Also exercise the AST dump and check for the expected node kinds. |

For a port, keep the same architecture and runtime for both snapshots. The
runner retains generated C, exported prototypes and headers, diagnostics,
the tree dump, and execution logs when `--output` is set. Run the suite again
with the ported compiler and compare the two directories. Generated labels,
temporary names, and the AST dump's address bytes are implementation details.
The automated checks pin successful behavior, rejection reasons, and the two
C interfaces without requiring byte-for-byte identical C.
