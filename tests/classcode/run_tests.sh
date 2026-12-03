#!/bin/bash
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
T="$ROOT/tests/classcode"
B=${BUILD_DIR:-$(mktemp -d /tmp/classcode-tests.XXXXXX)}
mkdir -p "$B/profiles"
CXX=${CXX:-c++}

INCS=(-I"$B" -I"$T/stubs" -I"$ROOT/spdatapickle" -I"$ROOT")
WARN=(-std=c++03 -Wall -Wextra -Werror)
GEN_WARN=(-Wno-c++11-compat-deprecated-writable-strings)
COV=(-fprofile-instr-generate -fcoverage-mapping)
GEN_SRC=(
	"$ROOT/spdatapickle/spdpsyntax.cpp"
	"$ROOT/spdatapickle/spdpname.cpp"
	"$ROOT/spdatapickle/spdpclasscode.cpp"
)

printf 'Build directory: %s\n' "$B"

"$CXX" "${WARN[@]}" "${GEN_WARN[@]}" "${COV[@]}" "${INCS[@]}" \
	"${GEN_SRC[@]}" "$T/generate.cpp" -o "$B/generate"
"$CXX" "${WARN[@]}" "${GEN_WARN[@]}" "${COV[@]}" "${INCS[@]}" \
	"${GEN_SRC[@]}" "$T/generator_unit.cpp" -o "$B/generator_unit"
"$CXX" "${WARN[@]}" "${GEN_WARN[@]}" "${COV[@]}" "${INCS[@]}" \
	"${GEN_SRC[@]}" "$T/cli_parse_stub.cpp" "$ROOT/spdatapickle/spxml2class.cpp" \
	-o "$B/spxml2class"
"$CXX" "${WARN[@]}" "${COV[@]}" "${INCS[@]}" \
	"$T/vector_whitebox.cpp" -o "$B/vector_whitebox"
"$CXX" "${WARN[@]}" "${GEN_WARN[@]}" "${COV[@]}" "${INCS[@]}" \
	"${GEN_SRC[@]}" "$T/cli_parse_stub.cpp" "$T/cli_print_test.cpp" -o "$B/cli_print_test"

export LLVM_PROFILE_FILE="$B/profiles/%p.profraw"
"$B/generate" "$B"
"$B/generator_unit"
"$B/vector_whitebox"
"$B/cli_print_test" > "$B/cli_print.log"
grep -q 'prefix = XYZ' "$B/cli_print.log"
grep -q 'struct = Sample' "$B/cli_print.log"
grep -q 'field { Value, int32, 0, "Count" }' "$B/cli_print.log"

# Compile every generated model. Compile-only models cover the full pointer
# matrix, all builtin wrappers, empty/nested/self-referencing structures.
for f in \
	dp_xyzaddrbookclass \
	dp_xyzdynamicclass \
	dp_xyztypesclass \
	dp_xyzmatrixclass \
	spdpbuiltinclass
do
	"$CXX" "${WARN[@]}" "${INCS[@]}" -c "$B/$f.cpp" -o "$B/$f.o"
done
"$CXX" "${WARN[@]}" "${INCS[@]}" \
	-c "$B/dp_xyzbuiltinuseclass.cpp" -o "$B/dp_xyzbuiltinuseclass.o"
"$CXX" "${WARN[@]}" "${INCS[@]}" -c "$T/function_compile.cpp" -o "$B/function_compile.o"

# Each generated header must also be usable on its own.
for f in \
	dp_xyzaddrbookclass \
	dp_xyzdynamicclass \
	dp_xyztypesclass \
	dp_xyzmatrixclass \
	spdpbuiltinclass
do
	printf '#include "%s.hpp"\nint main() { return 0; }\n' "$f" > "$B/include_$f.cpp"
	"$CXX" "${WARN[@]}" "${INCS[@]}" -c "$B/include_$f.cpp" -o "$B/include_$f.o"
done
printf '#include "dp_xyzbuiltinuseclass.hpp"\nint main() { return 0; }\n' > "$B/include_builtinuse.cpp"
"$CXX" "${WARN[@]}" "${INCS[@]}" \
	-c "$B/include_builtinuse.cpp" -o "$B/include_builtinuse.o"
printf 'generated models, function wrapper and standalone headers: OK\n'

RUNTIME_GENERATED=(
	"$B/dp_xyzaddrbookclass.cpp"
	"$B/dp_xyzdynamicclass.cpp"
	"$B/dp_xyztypesclass.cpp"
	"$B/spdpbuiltinclass.cpp"
)
"$CXX" "${WARN[@]}" -Wno-self-assign-overloaded "${COV[@]}" "${INCS[@]}" \
	"${RUNTIME_GENERATED[@]}" "$T/runtime_stubs.cpp" "$T/smoke.cpp" -o "$B/smoke"
"$B/smoke"

# Exercise real tool control flow with only XML parsing stubbed.
expect_cli_failure()
{
	local expected="$1"
	local pattern="$2"
	shift 2
	set +e
	"$@" > "$B/cli.log" 2>&1
	local status=$?
	set -e
	if [[ $status -eq 0 ]]; then
		printf 'CLI unexpectedly succeeded: %s\n' "$*" >&2
		return 1
	fi
	grep -q "$pattern" "$B/cli.log"
	if [[ $expected -ne 255 && $status -ne $expected ]]; then
		printf 'CLI status %s, expected %s\n' "$status" "$expected" >&2
		return 1
	fi
}

expect_cli_failure 255 "Usage:" "$B/spxml2class"
expect_cli_failure 1 "Failed to parse" "$B/spxml2class" "$B/parse-error.xml" "$B"
expect_cli_failure 1 "Cannot open" "$B/spxml2class" "$B/input.xml" "$B/not-present/output"
mkdir -p "$B/cli_cpp_error/dp_xyzaddrbookclass.cpp"
expect_cli_failure 1 "Cannot open" "$B/spxml2class" "$B/input.xml" "$B/cli_cpp_error"
mkdir -p "$B/cli_success"
"$B/spxml2class" "$B/input.xml" "$B/cli_success" > "$B/cli_success.log" 2>&1
grep -q 'spxml2class: Build .*\.hpp \.\.\. done' "$B/cli_success.log"
grep -q 'spxml2class: Build .*\.cpp \.\.\. done' "$B/cli_success.log"
[[ -f "$B/cli_success/dp_xyzaddrbookclass.hpp" ]]
[[ -f "$B/cli_success/dp_xyzaddrbookclass.cpp" ]]
mkdir -p "$B/cli_invalid"
expect_cli_failure 1 "Validation failed" \
	"$B/spxml2class" "$B/invalid-model.xml" "$B/cli_invalid"
grep -q "struct 'Sample' field 'Value'.*unknown custom type 'Missing'" "$B/cli.log"
[[ ! -e "$B/cli_invalid/dp_xyzaddrbookclass.hpp" ]]
[[ ! -e "$B/cli_invalid/dp_xyzaddrbookclass.cpp" ]]
mkdir -p "$B/cli_builtin"
"$B/spxml2class" "$B/builtin.xml" "$B/cli_builtin" > "$B/cli_builtin.log" 2>&1
[[ -f "$B/cli_builtin/spdpbuiltinclass.hpp" ]]
[[ -f "$B/cli_builtin/spdpbuiltinclass.cpp" ]]
[[ ! -e "$B/cli_builtin/dp_sp_dpbuiltinclass.hpp" ]]
grep -q '#include "spdatapickle/spdpbuiltin.hpp"' "$B/cli_builtin/spdpbuiltinclass.hpp"
grep -q '#include "spdatapickle/spdpbuiltin.hpp"' "$B/cli_builtin/spdpbuiltinclass.cpp"
printf 'CLI success, validation and builtin paths: OK\n'

# LeakSanitizer is unavailable on this macOS runtime; ASan/UBSan still catch
# invalid accesses, double frees, overflows and undefined behavior.
"$CXX" -std=c++03 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	-Wno-self-assign-overloaded "${INCS[@]}" \
	"${RUNTIME_GENERATED[@]}" "$T/runtime_stubs.cpp" "$T/smoke.cpp" -o "$B/smoke_asan"
ASAN_OPTIONS=detect_leaks=0 "$B/smoke_asan"
"$CXX" -std=c++03 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	"${INCS[@]}" "$T/vector_whitebox.cpp" -o "$B/vector_whitebox_asan"
ASAN_OPTIONS=detect_leaks=0 "$B/vector_whitebox_asan"

XCODE_LLVM=/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
if [[ -x "$XCODE_LLVM/llvm-profdata" && -x "$XCODE_LLVM/llvm-cov" ]]; then
	PROFDATA="$XCODE_LLVM/llvm-profdata"
	LLVM_COV="$XCODE_LLVM/llvm-cov"
elif command -v llvm-profdata >/dev/null 2>&1 && command -v llvm-cov >/dev/null 2>&1; then
	PROFDATA=$(command -v llvm-profdata)
	LLVM_COV=$(command -v llvm-cov)
else
	printf 'LLVM coverage tools not found; tests passed but coverage report was skipped.\n' >&2
	exit 0
fi

PROFILES=("$B"/profiles/*.profraw)
"$PROFDATA" merge -sparse "${PROFILES[@]}" -o "$B/coverage.profdata"
"$LLVM_COV" report -instr-profile "$B/coverage.profdata" \
	-object "$B/generate" \
	-object "$B/generator_unit" \
	-object "$B/spxml2class" \
	-object "$B/cli_print_test" \
	-object "$B/vector_whitebox" \
	-object "$B/smoke" \
	--sources "$ROOT/spdatapickle/spdpclasscode.cpp" \
	"$ROOT/spdatapickle/spdpvector.hpp" \
	"$ROOT/spdatapickle/spxml2class.cpp" | tee "$B/coverage.txt"

printf 'ALL CLASSCODE TESTS PASSED\nCoverage report: %s\n' "$B/coverage.txt"
