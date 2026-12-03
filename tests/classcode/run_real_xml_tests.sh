#!/bin/bash
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
T="$ROOT/tests/classcode"
DEPS=${CLASSCODE_DEPS_DIR:-$ROOT}

if [[ ! -f "$DEPS/spxml/Makefile" || ! -f "$DEPS/spjson/spjson/Makefile" ]]; then
	printf 'Expected spxml/Makefile and spjson/spjson/Makefile under %s.\n' "$DEPS" >&2
	if [[ -z ${CLASSCODE_DEPS_DIR:-} ]]; then
		printf 'From the repository root, run: git submodule update --init --recursive\n' >&2
	else
		printf 'Set CLASSCODE_DEPS_DIR to the parent of both full checkouts, or unset it to use the project submodules.\n' >&2
	fi
	exit 2
fi

DEPS=$(cd "$DEPS" && pwd)
SPXML_DIR="$DEPS/spxml"
SPJSON_DIR="$DEPS/spjson/spjson"

B=${BUILD_DIR:-$(mktemp -d /tmp/classcode-real-xml.XXXXXX)}
mkdir -p "$B"
B=$(cd "$B" && pwd)
S=$(mktemp -d "$B/src.XXXXXX")
P="$S/spdatapickle"
JSON_BUILD="$S/spjson/spjson"
mkdir -p "$P" "$S/spxml" "$JSON_BUILD" "$B/bin"
printf 'Build directory: %s\nSource copy: %s\n' "$B" "$S"

# Copy build inputs by name: even a previously built checkout must exercise
# the Makefile's generator -> builtin structs and wrappers -> library bootstrap.
cp "$ROOT/Makefile" "$S/"
(
	cd "$ROOT/spdatapickle"
	cp Makefile {addrbook,benchmark,builtin}.xml \
		sp{datapickle,xmlpickle,jsonpickle,pbpickle,xmlrpcpickle}.{cpp,hpp} \
		spdp{alloc,base64,classcode,code,metainfo,metautils,name,syntax,xml}.{cpp,hpp} \
		spdp{lib,vector}.hpp spxml2{class,struct}.cpp test{addrbook,benchmark}.cpp "$P/"
)
cp "$SPXML_DIR"/Makefile "$SPXML_DIR"/sp{dom,xml}*.{cpp,hpp} "$S/spxml/"
cp "$SPJSON_DIR/spjsonport.hpp" "$JSON_BUILD/"

# Keep an obsolete depfile from a snapshot-based build: it must not pull
# generated headers into the generator's own build graph.
printf 'spdpcode.o: spdpbuiltin.hpp\n' > "$P/spdpcode.d"
CXX=${CXX:-c++}
# First build only the struct tool: no pickle/spjson library or builtin
# outputs may be needed, even if a stale dependency file is present.
MAKE_FLAGS=(-j4 CXX="$CXX")
if [[ $(uname -s) == Darwin ]]; then
	CXX=clang++
	MAKE_FLAGS=(-j4 CC=clang++ CXX=clang++)
fi
make -C "$S/spxml" "${MAKE_FLAGS[@]}" libspxml.a
make -C "$P" "${MAKE_FLAGS[@]}" spxml2struct
[[ ! -e "$P/libspdatapickle.a" && ! -e "$JSON_BUILD/libspjson.a" ]]
for file in spdpbuiltin{,class}.{hpp,cpp}; do [[ ! -e "$P/$file" ]]; done
cp "$SPJSON_DIR"/Makefile "$SPJSON_DIR"/sp{json,pb}*.{cpp,hpp} "$SPJSON_DIR"/testpbcomm.{cpp,hpp} "$JSON_BUILD/"
make -C "$S" "${MAKE_FLAGS[@]}"

G=$(mktemp -d "$B/generated.XXXXXX")
mkdir -p "$G/builtin" "$G/special" "$G/invalid"

# Use the same input spelling as make so generated comments also match.
(
	cd "$P"
	./spxml2struct builtin.xml "$G/builtin"
	./spxml2class builtin.xml "$G/builtin"
	cd "$G/special" # No builtin.xml in the working or ordinary model directory.
	"$P/spxml2struct" "$T/realxml/special.xml" .
	"$P/spxml2class" "$T/realxml/special.xml" .
) > "$B/generation.log" 2>&1

# With only the struct output and the metainfo header on the include path,
# this would fail if the builtin header pulled the umbrella back in.
printf '#include "spdpbuiltin.hpp"\n' | "$CXX" -std=c++03 -x c++ -fsyntax-only -I"$G/builtin" -I"$P" -

for stem in spdpbuiltin spdpbuiltinclass; do
	for ext in hpp cpp; do cmp "$G/builtin/$stem.$ext" "$P/$stem.$ext"; done
	for missing in hpp cpp; do
		rm "$P/$stem.$missing"
		make -C "$P" "${MAKE_FLAGS[@]}" "$stem.hpp" "$stem.cpp"
		for ext in hpp cpp; do cmp "$G/builtin/$stem.$ext" "$P/$stem.$ext"; done
	done
done
grep -q 'getImplField' "$G/special/dp_xyzspecialclass.hpp"
if grep -Eq '(get|set)(Length|NumberCount)\(' "$G/special/dp_xyzspecialclass.hpp" ||
   grep -Eq '(get|set)(EmailCount|PhoneCount)\(' "$P/dp_xyzaddrbookclass.hpp"; then
	printf 'Referred count exposed on wrapper\n' >&2
	exit 1
fi
grep -q 'getImplField' "$G/special/dp_xyzspecialclass.cpp"
grep -q 'SP_DPRpcError_t' "$G/special/dp_xyzspecialstruct.hpp"
grep -q 'class XYZGetHolder' "$G/special/dp_xyzspecialclass.hpp"
printf 'Real XML generation, builtin regeneration and special wrappers: OK\n'

if "$P/spxml2class" "$T/realxml/invalid.xml" "$G/invalid" > "$B/invalid.log" 2>&1; then
	printf 'spxml2class unexpectedly accepted invalid.xml\n' >&2
	exit 1
fi
grep -q 'Missing' "$B/invalid.log"
[[ ! -e "$G/invalid/dp_xyzinvalidclass.hpp" ]]
[[ ! -e "$G/invalid/dp_xyzinvalidclass.cpp" ]]
printf 'Invalid XML rejection and no-output guarantee: OK\n'

for field in 'type="char" arraysize="8" format="raw"' 'type="*char" format="bytes"' 'type="int32" arraysize="8" format="text"' 'type="char" arraysize="32768" format="bytes"'; do
	printf '<metainfo prefix="XYZ" service="bad"><struct name="Bad"><field name="F" %s /></struct></metainfo>\n' "$field" > "$G/bad.xml"
	for tool in spxml2class spxml2struct; do
		if "$P/$tool" "$G/bad.xml" "$G/invalid" > "$B/format.log" 2>&1; then exit 1; fi
		grep -q "Invalid format=.*field 'F'" "$B/format.log"
	done
done

INCS=(-I"$S" -I"$S/spjson" -I"$P" -I"$G/special")
LIBS=("$P/libspdatapickle.a" "$S/spxml/libspxml.a" "$JSON_BUILD/libspjson.a")
"$CXX" -std=c++03 "${INCS[@]}" "$T/realxml/addrbook_runtime.cpp" \
	"$P/dp_xyzaddrbookstruct.o" "$P/dp_xyzaddrbookclass.o" "${LIBS[@]}" -o "$B/bin/addrbook_runtime"
compile_special()
{
	"$CXX" -std=c++03 "${INCS[@]}" "$T/realxml/special_runtime.cpp" \
		"$G/special/dp_xyzspecialstruct.cpp" "$G/special/dp_xyzspecialclass.cpp" "${LIBS[@]}" -o "$B/bin/special_runtime"
}
compile_special

"$B/bin/addrbook_runtime" | tee "$B/addrbook_runtime.log"
grep -q '^REAL_XML_RUNTIME_OK$' "$B/addrbook_runtime.log"
"$B/bin/special_runtime" | tee "$B/special_runtime.log"
grep -q '^REAL_XML_SPECIAL_RUNTIME_OK$' "$B/special_runtime.log"

# Change only the isolated builtin model. Recompile the *same* ordinary
# generated sources: the new builtin header must supply the extra entry.
awk '/<\/metainfo>/ { print "<struct name=\"ExtraBuiltin\"><field name=\"Value\" type=\"int32\" id=\"1\" /></struct>" } { print }' \
	"$P/builtin.xml" > "$P/builtin.xml.new"
mv "$P/builtin.xml.new" "$P/builtin.xml"
make -C "$P" "${MAKE_FLAGS[@]}" libspdatapickle.a
compile_special
"$B/bin/special_runtime" ExtraBuiltin

printf 'ALL REAL XML TESTS PASSED\nBuild directory: %s\n' "$B"
