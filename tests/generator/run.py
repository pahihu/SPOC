#!/usr/bin/env python3
"""Exercise the SPOC generator through translation, C compilation, and execution."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]

PROGRAMS = {
    "values": (),
    "arrays": (),
    "records": ("-xu",),
    "protocols": (),
    "parallel": (),
    "timers": (),
    "fracmul": (),
    "intrinsics_bits": (),
    "module_main": (),
    "c_interface": (),
}

RUNTIME_ERRORS = {
    "fracmul_overflow": "FRACMUL overflow",
    "bounds": "Range check",
    "conversion": "Type conversion failed range check",
}

COMPILE_ERRORS = {
    "wrong_type": "Type mismatch during assignment",
    "wrong_protocol": "Variable is not of correct type for protocol",
    "parallel_overlap": "Parallel use violation within replicated PAR",
    "bad_bound": "Subscript out of range",
    "bad_syntax": "syntax error",
    "bad_scope": "Could not find identifier",
}


class TestFailure(Exception):
    pass


def run_suite(work, arch, runtime_timeout):
    native_suffix = ".exe" if arch == "windows" else ""
    tools = REPO / "bin" / arch
    compiler = str(tools / ("occ2c" + native_suffix))
    omakef = str(tools / ("omakef" + native_suffix))
    make = os.environ.get("GNUMAKE", "make")
    env = dict(os.environ, SPOC=REPO.as_posix(), ARCH=arch)
    env["PATH"] = str(tools) + os.pathsep + env.get("PATH", "")
    make_env = env
    if os.name == "nt":
        msys_root = subprocess.check_output(
            ["cygpath", "-u", str(REPO)], env=env, text=True
        ).strip()
        make_env = dict(env, SPOC=msys_root)

    for folder in ("cases", "reject"):
        for path in (HERE / folder).iterdir():
            if path.is_file():
                shutil.copyfile(path, work / path.name)

    def invoke(case, command, *, stage="build", expect_error=None, timeout=120):
        log = work / f"{case}.{stage}.log"
        try:
            result = subprocess.run(
                command, cwd=work, env=make_env if command[0] == make else env,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, errors="replace", timeout=timeout, check=False,
            )
        except subprocess.TimeoutExpired as error:
            output = error.stdout or b""
            if isinstance(output, bytes):
                output = output.decode(errors="replace")
            log.write_text(output, encoding="utf-8")
            raise TestFailure(f"{' '.join(command)} timed out after {timeout}s") from error

        if stage == "build":
            with log.open("a", encoding="utf-8") as file:
                file.write("$ " + " ".join(command) + "\n" + result.stdout)
        else:
            log.write_text(result.stdout, encoding="utf-8")
        if expect_error:
            if result.returncode <= 0 or expect_error not in result.stdout:
                raise TestFailure(
                    f"expected error {expect_error!r}, got exit {result.returncode}\n"
                    f"{result.stdout}"
                )
        elif result.returncode:
            raise TestFailure(
                f"{' '.join(command)} exited {result.returncode}\n{result.stdout}"
            )
        return result.stdout.strip()

    def make_program(case, *options):
        invoke(case, [omakef, case, "-d", *options])
        invoke(case, [make, "-f", f"{case}.mkf", "CCOPTIONS=-DCHECK_INTERNALS"])

    def execute(case, name=None, *, expect_error=None):
        executable = f"./{name or case}{native_suffix}"
        return invoke(
            case, [executable], stage="run", expect_error=expect_error,
            timeout=runtime_timeout,
        )

    def run_program(case, options):
        if case == "module_main":
            invoke(case, [omakef, "export_lib.lib", "-d"])
            invoke(case, [make, "-f", "export_lib.mkf", "CCOPTIONS=-DCHECK_INTERNALS"])
            # The consumer expects the same archive naming used by lib-install.
            shutil.copyfile(work / "export_lib.a", work / "libexport_lib.a")
        if case == "c_interface":
            invoke(case, [
                "gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                "-c", "ffi_native.c", "-o", "ffi_native.o",
            ])
        make_program(case, *options)
        output = execute(case)
        if output != f"ok {case}":
            raise TestFailure(f"unexpected program output {output!r}")

    def check_runtime_error(case, message):
        make_program(case)
        output = execute(case, expect_error=message)
        if "ERROR FLAG raised" not in output or "unexpected" in output:
            raise TestFailure(f"unexpected runtime result\n{output}")

    def check_compile_error(case, message):
        output = work / f"{case}.c"
        invoke(
            case, [compiler, "-d", f"{case}.occ", "-o", output.name],
            stage="diagnostics", expect_error=message,
        )
        if output.exists():
            raise TestFailure(f"rejected source emitted {output.name}")

    def check_roundtrip(case):
        invoke(case, [compiler, "-d", "-po", "values.occ", "-o", "roundtrip.occ"])
        make_program(case)
        if execute(case):
            raise TestFailure("the Occam round trip produced unexpected output")

    def check_tree(case):
        tree = invoke(case, [compiler, "-i", "-d", "-zt", "-pc", "values.occ"], stage="tree")
        if not tree.startswith("Start\n") or any(
            kind not in tree for kind in ("DefFunc", "While", "Case")
        ):
            raise TestFailure("the AST dump omitted expected nodes")

    def check_simulated_server(case):
        shutil.copyfile(REPO / "examples" / "hello" / "hello.occ", work / "hello.occ")
        (work / "workspace_only.occ").write_text(
            "PROC main([]INT workspace)\n  SKIP\n:\n", encoding="utf-8"
        )
        for name, expected in (("timers", []), ("workspace_only", []),
                               ("hello", ["#define USE_SPOC_ISERVER"])):
            output = work / f"{name}_server.c"
            invoke(case, [compiler, "-d", "-s", f"{name}.occ", "-o", output.name])
            defines = [
                line for line in output.read_text(encoding="utf-8").splitlines()
                if line in ("#define USE_SPOC_ISERVER", "#define USE_SPOC_ASERVER")
            ]
            if defines != expected:
                raise TestFailure(f"{name} emitted server defines {defines!r}, expected {expected!r}")

    checks = [
        *((name, run_program, (options,)) for name, options in PROGRAMS.items()),
        *((name, check_runtime_error, (message,)) for name, message in RUNTIME_ERRORS.items()),
        *((name, check_compile_error, (message,)) for name, message in COMPILE_ERRORS.items()),
        ("roundtrip", check_roundtrip, ()),
        ("tree", check_tree, ()),
        ("simulated_server", check_simulated_server, ()),
    ]
    failed = 0
    for name, check, args in checks:
        try:
            check(name, *args)
        except (TestFailure, OSError) as error:
            print(f"FAIL {name}\n{error}", file=sys.stderr, flush=True)
            failed += 1
        else:
            print(f"PASS {name}", flush=True)

    print(f"{len(checks) - failed}/{len(checks)} generator checks passed")
    return int(bool(failed))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arch", help="architecture installed under bin/ and lib/")
    parser.add_argument("--output", type=Path, help="empty directory for generated files and logs")
    parser.add_argument("--timeout", type=int, default=10, help="seconds allowed per execution")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")

    arch_file = REPO / "build" / "ARCH"
    arch = args.arch or (arch_file.read_text().strip() if arch_file.is_file() else "")
    if not arch:
        parser.error("select an architecture in build/ or specify --arch")
    if not (REPO / "lib" / arch / "Runtime.mak").is_file():
        parser.error(f"install the SPOC libraries for {arch} before running the suite")

    if args.output:
        output = args.output.resolve()
        output.mkdir(parents=True, exist_ok=True)
        if any(output.iterdir()):
            parser.error("--output must be an empty directory")
        return run_suite(output, arch, args.timeout)
    with tempfile.TemporaryDirectory(prefix="spoc-generator-") as work:
        return run_suite(Path(work), arch, args.timeout)


if __name__ == "__main__":
    sys.exit(main())
