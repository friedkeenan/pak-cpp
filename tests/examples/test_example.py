#!/usr/bin/env python3

import difflib
import io
import subprocess
import sys

from pathlib import Path

def print_separator():
    print("--------------------------")

def separated_print(message):
    print(message)
    print_separator()

def print_output(name, contents):
    separated_print(name)

    if len(contents) <= 0:
        print("<empty>")
    else:
        print(contents)

    print_separator()

def test_example(binary_path, expected_output_path, timeout=10):
    binary_path = binary_path.resolve()

    p = subprocess.Popen([binary_path], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    with p:
        p.wait(timeout=timeout)

        test_failed = False

        if p.returncode != 0:
            separated_print(f"The example exited abnormally with return code '{p.returncode}'")

            test_failed = True

        stderr = p.stderr.read()

        if len(stderr) > 0:
            separated_print("The example unexpectedly printed to stderr")

            print_output("STDERR", stderr.decode())

            test_failed = True

        with expected_output_path.open("rb") as expected:
            output = io.BytesIO()

            output.writelines(
                difflib.diff_bytes(
                    difflib.unified_diff,

                    expected.readlines(),
                    p.stdout.readlines(),

                    fromfile = b"Expected",
                    tofile   = b"Actual"
                )
            )

            output = output.getvalue()

            if len(output) > 0:
                separated_print("The actual output of the example did not match the expected output")

                print_output("STDOUT DIFF", output.decode())

                test_failed = True

        if test_failed:
            sys.exit(1)

if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser()

    parser.add_argument("-b", "--binary", type=Path, required=True)
    parser.add_argument("-o", "--output", type=Path, required=True)

    args = parser.parse_args()

    test_example(args.binary, args.output)
