#ifndef MINI_LEXER_H
#define MINI_LEXER_H

#include <string>
#include <utility>
#include <vector>

// 单词类别号：输出文件使用这些固定编号，END 表示输入结束。
enum class TokClass : int {
    END = 0,//结束标记

    KW_IF = 1,
    KW_THEN = 2,
    KW_ELSE = 3,
    KW_BEGIN = 4,
    KW_END = 5,

    ID = 6,//标识符
    CONST = 7,
    ASSIGN = 8,//赋值符号“：=”

    PLUS = 9,
    MINUS = 10,
    STAR = 11,
    SLASH = 12,

    LT = 13,//"<"
    LE = 14,//“<=”
    GT = 15,//">"
    GE = 16,//">="
    EQ = 17,//"="

    NE = 18,//"<>"
    LPAREN = 19,//"("
    RPAREN = 20,//")"
    SEMI = 21   //";"
};

//单词
struct Token {
    TokClass category;//种类
    int value;//关键字，运算符，分隔符这些固定填-1    
    std::string lexeme; // 原始字符串
    int line;
    int col;//源码行列号
};

//错误信息
struct LexError {
    int line;
    int col;
    std::string message;
};


class Lexer {
public:
    explicit Lexer(std::string source);//explicit禁止隐式类型转换

    // 一次性扫描所有源码，返回所有token列表
    std::vector<Token> scanAll();

    const std::vector<LexError>& errors() const { return errors_; }
    const std::vector<std::string>& identifiers() const { return identifiers_; }//标识符表
    const std::vector<long long>& constants() const { return constants_; }
    //常数表

private:
    
    int peek(std::size_t k = 0) const;//预读
    
    int advance();//前进，更新位置指针和行列号

    void skipWhitespace();
    bool skipComment(int startLine, int startCol);//跳过块注释（）

    void scanIdentifier(); // 字母开头：先读完整单词，再区分关键字和标识符
    void scanNumber();     // 数字开头：检查格式和范围，再加入常数表
    void scanOperator();   // 其余字符：运算符、界限符、注释或非法字符

    //添加token，error在token_,error_
    void addToken(TokClass category, int value, std::string lexeme, int line, int col);
    void addError(int line, int col, std::string message);

    // 查表：已有则复用编号，没有则追加
    int getOrAddIdentifier(const std::string& name);
    int getOrAddConstant(long long value);

    std::string src_;//源码字符串
    std::size_t pos_; // 下一个待处理字符的下标，从 0 开始
    int line_;       // 待处理字符的行号，从 1 开始
    int col_;        // 待处理字符的列号，从 1 开始

    std::vector<Token> tokens_;
    std::vector<LexError> errors_;
    std::vector<std::string> identifiers_;
    std::vector<long long> constants_;
};


struct FixedTokenEntry {
    TokClass category;
    std::string lexeme;
};

// 固定表，按类别号升序；关键字表用于识别，两张表都用于输出。
const std::vector<FixedTokenEntry>& keywordTable();   // 1..5
const std::vector<FixedTokenEntry>& operatorTable();  // 8..21

#endif
