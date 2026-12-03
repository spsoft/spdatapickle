# Class code generator tests

本目录包含独立生成器测试和真实 XML 端到端测试。`run_tests.sh` 使用仓库内真实的生成器和 `spdpvector.hpp`，仅在 `spxml` / `spjson` / pickle / metainfo 边界使用桩实现；`run_real_xml_tests.sh` 则编译、链接并运行真实外部依赖，不使用这些桩。

## 独立生成器测试运行

```bash
tests/classcode/run_tests.sh
```

可通过 `BUILD_DIR` 指定构建目录；默认在 `/tmp/classcode-tests.*` 创建临时目录，不在仓库留下生成代码或覆盖率产物。脚本要求 Bash、支持 C++03 的 Clang/GCC；覆盖率报告需要 LLVM `llvm-profdata` 和 `llvm-cov`。

## 真实 XML 端到端测试

### 依赖获取

默认使用仓根的 `spxml/` 和 `spjson/` 两个子模块。首次克隆时一并获取：

```bash
git clone --recurse-submodules https://github.com/spsoft/spdatapickle.git
cd spdatapickle
```

已有仓库请在仓根运行 `git submodule update --init --recursive`。可直接在仓根构建：Linux 用 `make -j4`，macOS 用 `make -j4 CC=clang++ CXX=clang++`。运行端到端测试不需要预先构建。

脚本只读取依赖，不会克隆或修改子模块。要改用外部 checkout，可显式设置 `CLASSCODE_DEPS_DIR` 为两个完整 checkout 的共同父目录。无论依赖来自哪里，都必须有 `spxml/Makefile` 和 `spjson/spjson/Makefile`；缺失时脚本以状态 2 退出。

每次运行都在 `BUILD_DIR` 下创建与仓根布局一致的源码副本，只复制 Makefile、所需源码、头文件和模型 XML，不复制已生成的 builtin 文件、对象、库或可执行文件。spjson 的头文件保留在 `spjson/spjson/`，通过外层 `spjson/` 查找；测试链接副本中新建的 `spjson/spjson/libspjson.a`。

### 运行

```bash
tests/classcode/run_real_xml_tests.sh
# 或从指定目录读取依赖：
CLASSCODE_DEPS_DIR=/tmp/classcode-deps tests/classcode/run_real_xml_tests.sh
```

可通过 `BUILD_DIR` 指定构建目录，默认创建 `/tmp/classcode-real-xml.*`；脚本要求 Bash 和支持 C++03 的 Clang/GCC，最后会打印保留构建产物的目录。

### 验证范围

- 在不含四个 builtin 生成文件的副本中，并行运行正式 Makefile；两个生成器均不链接 `libspdatapickle`，由 `builtin.xml` 生成 struct 和 class 两对文件后再编译消费者；
- 两个工具将同一个 `builtin.xml` 独立生成到空目录，逐字节比较四个文件；逐个删除构建副本里的产物，再次并行请求同对的两个目标，检查恢复结果；
- 对 `realxml/special.xml` 运行 struct+class 生成：校验物理计数仅出现在 C struct、普通 `Count` 仍可写；对固定文本、定长 bytes、计数二进制与数值列表做深拷贝及 XML/XML-RPC/JSON/PB 往返，并保留 `getImplField`、`SP_DPRpcError_t` 和 `XYZGetHolder` 的测试；
- 确认 `realxml/invalid.xml` 使 class 工具非零退出、诊断包含 `Missing`，且 class header/cpp 均未落盘；
- 两个 runtime 均链接本次构建的三个静态库：addrbook 使用 Makefile 生成并编译的 struct/class 对象，special 使用刚生成的 struct/class 源码。special 检查 metadata 以 `Holder` 开头，随后逐项匹配 builtin 表；在副本的 builtin 模型末尾追加测试结构后，不重新生成 special，再编译运行以验证新增条目也在表中。

成功时脚本以状态 0 退出并输出 `ALL REAL XML TESTS PASSED`。

## 测试层次

### 1. 生成器单元测试：`generator_unit.cpp`

对生成的头文件和实现文本做精确断言：

- 完整类接口、头文件引用、文件注释、字段名大小写；
- C++ 关键字参数名规避，例如 `Char -> charValue`、`Class -> classValue`；
- 9 种基类型的标量和定长数组；
- 字符串、二进制 buffer、8 种非 char 基类型的单指针和动态数组；
- 非指针 struct、struct 定长数组、带/不带计数的 struct 列表；
- builtin struct、空 struct、自引用 struct，以及直接 renderer 对无效 `referto` 的兼容行为；
- 所有权、自赋值保护及列表返回对象；
- `validate()` 对空/非法标识符、重复 struct/field/accessor、未知类型、非法 `referto`、负数组长度、指针定长数组的逐条拒绝；
- `Impl` 字段生成 `getImplField/setImplField`，并与类自身的 `getImpl()` 同时编译、运行；
- `SP_DPRpcError` 在 builtin 类型、raw type、type enum、wrapper class 名称中的完整映射；
- `getContact(SP_DPString, Contact)` 的 function wrapper 声明、实现及 struct 之后的生成顺序；
- builtin 专用 `spdpbuiltinclass.hpp/.cpp` 文件名和 `spdpbuiltin.hpp` 引用。

### 2. 全模型编译：`generate.cpp`

生成并严格编译六组模型：

- `addrbook`：字符串、嵌套 builtin、struct 列表及 `getContact` function wrapper；
- `dynamic`：二进制、动态数组、单指针、定长数组；
- `types`：全部标量及定长数组的运行时模型；
- `matrix`：全部基类型指针组合的编译模型；
- `builtin`：与 `builtin.xml` 对应的全部 builtin wrapper 编译模型；
- `builtinuse`：builtin 列表、嵌套/空/自引用 struct 的编译模型。

所有模型使用 `-std=c++03 -Wall -Wextra -Werror`，并分别验证生成头文件可独立包含。`function_compile.cpp` 额外实例化 `XYZGetContact` 并检查 request/response wrapper 指针类型。

`run_tests.sh` 在 `BUILD_DIR` 内从等价于 `builtin.xml` 的测试语法树生成并编译 `spdpbuiltinclass.hpp/.cpp`，同时检查生成头可独立包含。它不读取或比较源码树中的 wrapper；真实 `builtin.xml` 的从零构建和重复生成由端到端脚本验证。

### 3. 运行时测试：`smoke.cpp`

覆盖：

- 构造、析构、拷贝、赋值、自赋值；
- 非拥有包装和共享 `impl` 的别名赋值；
- 深拷贝、字符串自赋值、二进制及动态数组；
- 全标量/定长数组矩阵；
- struct 列表缓存、append、固定容量、动态扩容、同列表自追加；
- 两种 struct item（Email、PhoneNumber）的 vector 实例化。

### 4. Vector 白盒测试：`vector_whitebox.cpp`

覆盖正常 API 难以触达的状态：

- 空 `listPtr` / `countPtr`、空列表、负计数；
- 计数与容量不一致、缓存数组缺失；
- 固定容量、预留容量、无需扩容和需要扩容的 append；
- `calloc` 故障注入：构造缓存失败、列表扩容失败、扩容后缓存分配失败。

### 5. CLI 测试

使用真实 `spxml2class.cpp`，只替换 XML parse 实现：

- 参数不足、解析失败；
- 语义校验失败并非零退出，且 header/cpp 均未创建；
- header 打开失败、cpp 打开失败；
- 普通模型与 builtin 专用文件名/include 的正常生成及日志；
- `usage()` 和 `printSyntaxTree()` 调试函数。

### 6.  Sanitizer 与覆盖率

smoke 和 vector 白盒测试均使用 ASan/UBSan 再运行一次。macOS 当前运行时不支持 LeakSanitizer，因此设置 `detect_leaks=0`；这里没有独立的泄漏数量报告。

脚本最后合并 LLVM profile，输出以下文件的行、函数、区域和分支覆盖率：

- `spdatapickle/spdpclasscode.cpp`
- `spdatapickle/spdpvector.hpp`
- `spdatapickle/spxml2class.cpp`

当前基线：

| 文件 | 行覆盖 | 函数覆盖 | 区域覆盖 | 分支覆盖 |
| --- | --- | --- | --- | --- |
| `spdpclasscode.cpp` | 100% | 100% | 100% | 100% |
| `spdpvector.hpp` | 100% | 100% | 97.06% | 83.33% |
| `spxml2class.cpp` | 97.01%* | 100% | 100% | 100% |

`*` CLI 的两个未计执行行是块起始大括号/函数返回处的 LLVM 行映射计数，对应区域均已执行。Vector 剩余分支主要是不同模板实例中的短路防御分支；所有可执行行和函数均已覆盖。

## 边界说明

`run_tests.sh` 完整覆盖的是**生成器及生成代码的独立测试边界**：真实 `spxml2class.cpp` 和当前生成器生成的 builtin 文件均已纳入测试，但 XML parse 仍使用桩实现。外部 `spxml` / `spjson` 的真实构建与 XML 到运行时的端到端验证由 `run_real_xml_tests.sh` 负责；两组测试都没有对所有生成类做分配失败故障注入。
