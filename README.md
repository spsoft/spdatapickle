What is it?

SPDataPickle is a library use to serialize and deserialize C structures to and from XML/JSON/ProtoBuf

Quick Example

You write a .xml file like this:

```
<metainfo prefix="XYZ" filename="account">  
    <struct name="Person">  
        <field name="id"    type="int32" />  
        <field name="name"  type="*char" />  
        <field name="email" type="*char" />  
    </struct>  
</metainfo> 
```

Then you process it with spxml2struct, the SPDataPickle tools, to produce code in pure C.

```
enum {  
    eTypeXYZPerson = eTypeSPDPUserDefine + 1   
};  
  
typedef struct tagXYZPerson {  
    int mId;  
    char * mName;  
    char * mEmail;  
} XYZPerson_t;  
  
typedef struct tagSP_DPMetaInfo SP_DPMetaInfo_t;  
extern SP_DPMetaInfo_t * gXYZAccountMetaInfo;  
Then, you use that code like this:

XYZPerson_t person;  

person.mId = 123;  
person.mName = strdup( "Bob" );  
person.mEmail = strdup( "bob@example.com" );  

SP_XmlStringBuffer buffer;  

SP_XmlPickle pickle( gXYZAccountMetaInfo );  
pickle.pickle( &person, sizeof( person ), eTypeXYZPerson, &buffer );  

printf( "%s\n", buffer.getBuffer() );  

XYZPerson_t other;  
pickle.unpickle( buffer.getBuffer(), buffer.getSize(),  
        eTypeXYZPerson, &other, sizeof( other ) );  

printf( "id %d, name %s, email %s\n", other.mId, other.mName, other.mEmail );  

SP_DPAlloc alloc( gXYZAccountMetaInfo );  

alloc.free( &person, sizeof( person ), eTypeXYZPerson );  
alloc.free( &other, sizeof( other ), eTypeXYZPerson );
```

```
<Person>  
<id>123</id>  
<name>Bob</name>  
<email>bob@example.com</email>  
</Person>  
  
id 123, name Bob, email bob@example.com 
```

Class wrapper generation
------------------------

Run `spxml2class <xml file> <output dir>` to generate C++03 wrapper classes. The tool validates identifiers, duplicate structs/fields/accessors, field types and `referto` counters before opening either output file; invalid models produce named diagnostics and a non-zero exit status. Pointer fields with a positive fixed `arraysize` are rejected because the current class representation cannot express them correctly. A field named `Impl` uses `getImplField()` / `setImplField()` so it does not conflict with the wrapper's own `getImpl()`.

### Lists and fixed character fields

```xml
<field id="1" name="Numbers" type="*int32" referto="NumberCount" />
<field id="2" name="NumberCount" type="int32" />
<field id="3" name="Type" type="char" arraysize="10" />
<field id="4" name="Token" type="char" arraysize="8" format="bytes" />
```

`referto` names a scalar integer in the same struct (in either order). The C layout and field IDs still include both fields. The C++ wrapper exposes the list, not a second getter/setter for its count. An unrelated scalar named `Count` still has `getCount()` and `setCount()`. A struct list requires an `int32` count; two lists cannot share a count. Use `getImpl()` only if you need the underlying C struct and can maintain its invariants yourself.

```cpp
model.setNumbers(values, 3);                // copies three elements
int32_t n;                                 // use the IDL counter's C type
const int32_t *p = model.getNumbers(n);     // replaces getNumbers() + getNumberCount()
contact.getEmailList()->append(&email);    // getItem(i), getCount() on the same list
SP_DPBuffer image(contact.getImage());
image.setBuffer(data, length);
const char *bytes = image.getBuffer(n);    // replaces getBuffer() + getSize()
```

Numeric pointers and `*char` with `referto` use this counted API (element count, or byte count for `*char`). A null source or non-positive length clears the list. Returned pointers borrow the object's storage; do not retain them across replacement or destruction. Uncounted `*char` remains text. The wrapper's length parameter uses the declared counter type; this does not widen the old codecs' count support (`int32` is recommended for portable round trips).

Fixed `char[N]` defaults to text (`format="text"` is equivalent). `email.setType("work")` copies at most N−1 bytes, supports overlapping input, and always NUL-terminates; NULL clears the field. `getType()` returns `const char *`. Fixed binary data must opt in to `format="bytes"`: `model.setToken(data, size)` returns false without modifying the field unless data is non-null and size is exactly N. `size_t size; const unsigned char *token = model.getToken(size);` reads all N bytes, including zeros. `format` is valid only on fixed `char` arrays; the capacity must fit the existing signed-short metadata size (1–32767).

Regenerate both struct metadata and wrappers, rebuild consumers and link the matching runtime. Unannotated models keep their existing wire representations; opting a field into `bytes` changes its contract to Base64 in XML, XML-RPC and JSON, and an exact-length binary value in Protocol Buffers. Do not change an existing text field to `bytes` unless its readers migrate too.

A function definition describes typed request and response wrappers, without generating network transport code:

```xml
<function name="getContact">
    <request type="SP_DPString" />
    <response type="Contact" />
</function>
```

For the `XYZ` prefix this generates `XYZGetContact`, whose `getRequest()` and `getResponse()` return `SP_DPString *` and `XYZContact *` respectively.

Building from the repository root
---------------------------------

Clone the repository with its two submodules:

```sh
git clone --recurse-submodules https://github.com/spsoft/spdatapickle.git
cd spdatapickle
```

For an existing checkout, run `git submodule update --init --recursive` from the repository root. Both submodules are full checkouts: the spxml Makefile and headers are in `spxml/`, while the spjson Makefile and headers are in `spjson/spjson/`. The root build produces `spxml/libspxml.a` and `spjson/spjson/libspjson.a` in place; no symlinks are needed.

From the repository root, build with `make -j4` on Linux. On macOS, explicitly use Clang for both compiler variables so the dependency Makefiles also use it:

```sh
make -j4 CC=clang++ CXX=clang++
```

After either build, run `./spdatapickle/testaddrbook 0` to exercise the generated address-book wrapper with dynamic and fixed-capacity email lists.

The GNU Make build first links `spxml2struct` and `spxml2class` against spxml (with the spjson port header), without `libspdatapickle` or generated headers. The tools read `builtin.xml` to generate `spdatapickle/spdpbuiltin.{hpp,cpp}` and `spdatapickle/spdpbuiltinclass.{hpp,cpp}` before compiling consumers. All four files are build outputs; edit the XML, not the generated files. Ordinary models still use `spxml2struct <model> <outdir>`; their metadata lists contain their own structs followed by the builtin entries in XML order, without another XML input. The legacy win32 projects have not been updated to run these generation steps.

`tests/classcode/run_tests.sh` exercises the class generator with stubs. `tests/classcode/run_real_xml_tests.sh` uses the project submodules by default (set `CLASSCODE_DEPS_DIR` to use another parent directory containing both checkouts). It builds a fresh source copy without the four generated files, compares them with an independent generation, and checks addrbook, special-model and builtin metadata behavior. See the [test README](tests/classcode/README.md) for dependency setup and invocation.
