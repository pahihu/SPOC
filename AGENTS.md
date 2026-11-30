# SPOC development

## Build and test

- Follow the root README for installation. Set `SPOC` to the checkout and put
  `bin/$ARCH` on `PATH`. Use `ARCH=linux`, `ARCH=darwin`, or `ARCH=windows`
  for the supported host build. Use the Git for Windows SDK shell for Windows.
- Use GNU make 4.3 or newer, Bison 3.8 or newer, Flex, and a C toolchain.
  `make -C build generate-c` regenerates the Bison and Flex frontend.
- Run `python3 tests/generator/run.py` after installing the standard libraries.
  Use `--output` with an empty directory to retain the generated code and
  diagnostics for a port comparison.
- Install libraries separately for the `switch`, `pthreads`, and `pthreadpool`
  runtimes. Use `SPOC_RUNTIME=pthreadpool sh ./rebuild-arch.sh` to rebuild an
  existing installation for the worker pool. All generated objects in an
  executable use the same runtime. Test the pool with one worker and again
  with multiple workers.
- Treat files emitted in `build/`, `bin/$ARCH/`, and `lib/$ARCH/` by the
  normal build as local artifacts. Some C sources in `build/` are tracked
  compiler sources. Check `git status` before including build output.

## Compiler changes

- The active grammar and token matcher are `source/c/occam.y` and
  `source/c/occam.l`. The indentation-aware scanner is `source/c/Lexer.c`.
- Compiler allocation, strings, identifier interning, and sets are implemented
  in `source/c/Compiler*.c`. The table of scanner keywords is
  `source/c/KeyTable.h`.
- The AST is defined in `build/TreeNodes.def` and implemented in `build/Tree.c`.
  Keep kind IDs and shared field offsets compatible with the semantic passes.
  The pass visitors, lowering, and emitters in `build/` are maintained C
  sources. Their statement order carries dependencies between attributes.
- Preserve the compiler pass order, including retyping after lowering. Check
  diagnostics, generated headers and library interfaces, and runtime results
  when changing an AST representation or pass.
- Write Occam fixtures with two-space indentation. Use explicit fixed-width
  literal types for fixed-width channels and foreign C parameters. Use C
  identifiers for `EXTERN_C` names because SPOC emits them into calls.
