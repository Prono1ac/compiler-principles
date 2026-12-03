# Mini 语言词法分析器（实习一）

C++17 实现的 Mini 语言词法分析器：读入以 `#` 结尾的源程序，按最长匹配识别关键字、标识符、无符号整数、运算符与界限符，输出属性字序列 `(类别号, 自身值)`、标识符表、常数表、关键字表、运算符表和错误报告。所有结果写入输出目录下的固定文件名，扫描中出错不中断，继续扫描并逐条报告 `行:列: 原因`。

## 目录结构

```
实习一_词法分析\
  build.bat            构建脚本（g++ -std=c++17 -static）
  demo.bat             构建 + 两个用例的演示
  README.md            本文件
  mini_lexer.exe       构建产物
  src\lexer.h          单词类别号、Token/LexError、Lexer 声明
  src\lexer.cpp        扫描主循环、最长匹配、错误恢复、标识符表/常数表
  src\main.cpp         CLI、文件读写、输出格式、退出码
  test\run_tests.py    回归测试驱动
  test\cases\<用例>\    input.mini + expected\ 下的期望输出
  out\                 运行产物（可随时删除）
```

## 代码阅读路线

建议先理解扫描流程，再看命令行和文件读写细节：

1. `src/lexer.h` 的 `Token`：一个单词保存类别、表中编号、原文和行列位置。例如 `x := 10 #` 中，`x` 的自身值指向标识符表，`10` 的自身值指向常数表，而不是直接保存数字 10。
2. `src/lexer.cpp` 的 `scanAll()`：跳过空白，按首字符选择识别函数，遇到 `#` 结束。这是整个词法分析器的主线。
3. `peek()` 和 `advance()`：前者只看字符，后者取走字符并更新行列号。`peek(1)` 用于判断双字符符号和注释开头。
4. `scanIdentifier()`、`scanNumber()`、`scanOperator()`：分别处理字母、数字和其他字符。最长匹配表示尽量读完整个单词，例如 `ifx` 是一个标识符，不能拆成 `if` 和 `x`。
5. `getOrAddIdentifier()` 和 `getOrAddConstant()`：查表并去重，编号从 1 开始。同一个名字或数值再次出现时，复用原编号。
6. `src/main.cpp` 的 `main()`：依次完成解析参数、读文件、调用扫描器、格式化结果、写文件和打印汇总。参数直接从标准的 `argc` 和 `argv` 读取。

可以用 `test/cases/if_else/input.mini` 对照扫描过程，再看同目录的 `expected` 结果。

## 构建

在工程根目录打开 cmd：

```bat
build.bat
```

等价命令：

```bat
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -static -o mini_lexer.exe src\main.cpp src\lexer.cpp
```

`-static` 静态链接 libstdc++/libgcc/winpthread，`mini_lexer.exe` 只依赖系统 DLL（KERNEL32 / UCRT），拷到其它机器可直接运行。若本机 MinGW 不支持 `-static`，改用 `-static-libgcc -static-libstdc++`。

## 用法

```bat
mini_lexer.exe <source.mini> [-o <outdir>]
```

- `<outdir>` 缺省为 `out`，不存在时自动创建。
- 退出码：`0` 无词法错误；`1` 存在词法错误（输出文件仍全部生成）；`2` 命令行/文件读写错误（错误信息写 stderr）。

示例：

```bat
mini_lexer.exe test\cases\if_else\input.mini -o out\if_else
type out\if_else\tokens.txt
```

stdout 打印可读清单与汇总，便于验收：

```
line:col<TAB>lexeme<TAB>(class, value)
...
tokens=N identifiers=N constants=N errors=N
```

有词法错误时，错误行同时写 stderr。

## 词法规范

### 字符与预处理

- 源文件按字节读入；开头的 UTF-8 BOM（`EF BB BF`）跳过，行列从 `1:1` 起算。
- 只支持 ASCII：字母 `[A-Za-z]`、数字 `[0-9]`；非 ASCII 字节逐个报“非法字符”，每字节列号 +1。
- 空格、制表、回车、换行一律忽略；`\n` 行号 +1、列号归 1；`\r` 只使列号 +1（CRLF 只换一行）。
- 注释 `/* ... */` 不嵌套，内部一切字符（含 `#`）都被忽略；到 EOF 未闭合则报错。
- `#` 是输入结束符：扫描到 `#` 立即停止，`#` 之后的字符一律不扫描、不报错，`#` 本身输出 `END`。

### 单词类别与编码

| 类别号 | 枚举名 | 词素 | 自身值 |
|---:|---|---|---|
| 0 | `END` | `#` | `-` |
| 1 | `KW_IF` | `if` | `-` |
| 2 | `KW_THEN` | `then` | `-` |
| 3 | `KW_ELSE` | `else` | `-` |
| 4 | `KW_BEGIN` | `begin` | `-` |
| 5 | `KW_END` | `end` | `-` |
| 6 | `ID` | `letter (letter\|digit)*` | 标识符表 1 基下标 |
| 7 | `CONST` | `digit+` | 常数表 1 基下标 |
| 8 | `ASSIGN` | `:=` | `-` |
| 9 | `PLUS` | `+` | `-` |
| 10 | `MINUS` | `-` | `-` |
| 11 | `STAR` | `*` | `-` |
| 12 | `SLASH` | `/` | `-` |
| 13 | `LT` | `<` | `-` |
| 14 | `LE` | `<=` | `-` |
| 15 | `GT` | `>` | `-` |
| 16 | `GE` | `>=` | `-` |
| 17 | `EQ` | `=` | `-` |
| 18 | `NE` | `<>` | `-` |
| 19 | `LPAREN` | `(` | `-` |
| 20 | `RPAREN` | `)` | `-` |
| 21 | `SEMI` | `;` | `-` |

正规式：

| 记号 | 正规式 |
|---|---|
| `letter` | `[A-Za-z]` |
| `digit` | `[0-9]` |
| `ID` | `letter (letter\|digit)*` |
| `CONST` | `digit+`（值 ≤ 2147483647） |
| 关键字 | `if` \| `then` \| `else` \| `begin` \| `end` |
| 运算符/界限符 | `:=` \| `+` \| `-` \| `*` \| `/` \| `<` \| `<=` \| `>` \| `>=` \| `=` \| `<>` \| `(` \| `)` \| `;` |
| 注释 | `/* (任意非 * 或 * 非 / 的字符)* */` |
| 结束符 | `#` |

约定：

- 关键字区分大小写，全小写；先按标识符最长匹配，再查关键字表，因此 `ifx` 是标识符而不是 `if` + `x`。
- 标识符不含下划线，`_` 按非法字符处理。
- 整数只有无符号十进制；负数是 `MINUS` 后接 `CONST`。
- 标识符表、常数表按首次出现顺序 1 基编号，重复项复用同一编号；关键字与运算符不占这两张表。

### 最长匹配与错误规则

| 输入 | 处理 |
|---|---|
| `<` 后接 `=` / `>` | `LE` / `NE`，否则 `LT` |
| `>` 后接 `=` | `GE`，否则 `GT` |
| `:` 后接 `=` | `ASSIGN`；否则报 `':' 后缺少 '='`，只消费 `:`，继续扫描 |
| `/` 后接 `*` | 跳过注释；否则 `SLASH` |
| 数字后紧跟字母 | 消费整个连续字母数字串，报 `数字格式错误 '<run>'`，不产生任何单词 |
| 数值 > 2147483647 | 报 `整数常量越界 '<lexeme>'`，不产生 `CONST` |
| 其它未定义字符 | 报 `非法字符 '<c>'`，只消费该字符；不可打印/非 ASCII 字节显示为 `'\xNN'` |
| 注释到 EOF 未闭合 | 在 `/*` 起始位置报 `注释未闭合`，扫描结束 |
| EOF 前没有 `#` | 在 EOF 处报 `缺少结束符 '#'`，仍输出 `END` |
| 空文件 | 报 `1:1: 缺少结束符 '#'`，`tokens.txt` 只有 `(0, -)` |

错误文本固定为 `行:列: 消息`（列号 1 基，位置取错误起始字符）。所有错误按扫描顺序全部输出；有错误时退出码为 1。

## 输出文件

输出目录下固定六个文件，每次运行全部覆盖写：

| 文件 | 格式 | 说明 |
|---|---|---|
| `tokens.txt` | `(类别号, 自身值)` | 每行一个单词；`ID`/`CONST` 打印 1 基表下标，其余打印 `-` |
| `identifiers.txt` | `下标<TAB>名字` | 按首次出现顺序 |
| `constants.txt` | `下标<TAB>十进制值` | 按首次出现顺序 |
| `keywords.txt` | `类别号<TAB>词素` | 固定 5 行 |
| `operators.txt` | `类别号<TAB>词素` | 固定 14 行（8..21） |
| `errors.txt` | `行:列: 消息` | 无错误时为空文件 |

`mini_lexer.exe test\cases\if_else\input.mini -o out\if_else` 得到：

```
tokens.txt                identifiers.txt   constants.txt
(1, -)                    1<TAB>x           1<TAB>10
(6, 1)                    2<TAB>y           2<TAB>1
(13, -)                                     3<TAB>2
(7, 1)
(2, -)
(6, 2)
(8, -)
(6, 1)
(9, -)
(7, 2)
(3, -)
(6, 2)
(8, -)
(6, 1)
(11, -)
(7, 3)
(0, -)
```

`errors.txt` 为空，退出码 0。

## 测试

```bat
python test\run_tests.py
```

驱动遍历 `test\cases\*\`，用临时输出目录运行 `mini_lexer.exe`，逐行比对 `tokens.txt`、`identifiers.txt`、`constants.txt`、`errors.txt` 与 `exit_code.txt`（统一 `\r\n`→`\n`，忽略末尾空行差异），失败时打印 `difflib` 差异并继续跑完，最后汇总。期望输出 `14 cases, 14 passed`。

期望文件全部按规范手算，不用程序输出反向生成。

| 用例 | 覆盖点 |
|---|---|
| `assignment` | 赋值语句、重复标识符复用下标、常数编号 |
| `if_else` | 完整 if-then-else 程序的 token 序列 |
| `nested_if_begin` | 嵌套 `begin/end`、`;` |
| `ops` | 全部运算符/界限符，双字符运算符最长匹配 |
| `keyword_boundary` | `ifx` 与 `if` 的区分 |
| `comments` | 多行注释、注释内含 `#` 与 `:=` |
| `terminator_data` | `#` 之后的内容不扫描 |
| `illegal_char` | 非法字符报错后继续扫描 |
| `bad_number` | `12ab` 整体报错、不产生单词 |
| `unterminated_comment` | 注释未闭合 + 缺 `#` 双错误 |
| `colon` | `:` 后缺 `=` |
| `missing_hash` | 缺结束符仍补充 `END` |
| `overflow` | 整数越界 |
| `multi_error` | 多条错误按顺序全部输出 |

## 验收演示

```bat
demo.bat
```

脚本先构建，然后跑 `if_else`（正确程序）与 `bad_number`（错误程序），打印各自的退出码与 `tokens.txt` / `identifiers.txt` / `constants.txt` / `errors.txt`，最后 `pause`。

## 附：Mini 语言文法（编写测试程序用）

```
Program    -> StmtList #
StmtList   -> Stmt { ; Stmt }
Stmt       -> id := Expr
            | if Expr then Stmt [ else Stmt ]
            | begin StmtList end
Expr       -> SimpleExpr [ RelOp SimpleExpr ]
SimpleExpr -> Term { (+|-) Term }
Term       -> Factor { (*|/) Factor }
Factor     -> id | num | ( Expr )
RelOp      -> < | <= | > | >= | = | <>
```

## 实现要点

- `Lexer::scanAll()` 主循环：跳过空白 → EOF 补 `missing terminator '#'` 与 `END` → `#` 发 `END` 并终止 → 字母走 `scanIdentifier` → 数字走 `scanNumber` → 其余走 `scanOperator`。
- 位置在单词**起始**字符处记录；`advance()` 维护 `pos/line/col`，`\n` 重置列号。
- 数字上限用 `unsigned long long` 累加，一旦 `> 2147483647` 立即置溢出标志，避免继续乘 10 溢出。
- 参数直接使用 `main()` 的 `argc` / `argv`，通过 `std::filesystem::path` 构造路径。Windows 下非 ASCII 路径受本地字符编码限制，建议从工程目录运行并传入英文相对路径，例如 `test/cases/if_else/input.mini`。
- 错误消息与用法提示采用 UTF-8 中文编码（`build.bat` 指定 `-finput-charset=UTF-8 -fexec-charset=UTF-8`，`demo.bat` 通过 `chcp 65001` 切换控制台代码页）；关键词、运算符与输出文件名仍为 ASCII。
