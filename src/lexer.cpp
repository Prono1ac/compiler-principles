#include "lexer.h"

namespace {

bool isAlphaByte(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}//英文字母

bool isDigitByte(int c) { return c >= '0' && c <= '9'; }//数字

bool isAlphaNumByte(int c) { return isAlphaByte(c) || isDigitByte(c); }

const unsigned long long kMaxConstant = 2147483647ULL;//2^31-1

// 把字符转成方便报错展示的字符串（有些字符是不可见的，比如换行，输出成\xHH16进制形式）
std::string describeByte(int c) {
    if (c >= 0x20 && c <= 0x7E) {
        return std::string(1, static_cast<char>(c));
    }
    static const char* const kHexDigits = "0123456789ABCDEF";
    const unsigned byte = static_cast<unsigned>(c) & 0xFFu;
    std::string text = "\\x";
    text.push_back(kHexDigits[byte >> 4]);
    text.push_back(kHexDigits[byte & 0x0Fu]);
    return text;
}

} // namespace

Lexer::Lexer(std::string source) : src_(std::move(source)), pos_(0), line_(1), col_(1) {
    // 判断开头三字节是不是 UTF-8 BOM（win文本文件自带的标记），如果是直接删掉
    if (src_.size() >= 3 && static_cast<unsigned char>(src_[0]) == 0xEF &&
        static_cast<unsigned char>(src_[1]) == 0xBB &&
        static_cast<unsigned char>(src_[2]) == 0xBF)//转无符号再比较
         {
        src_.erase(0, 3);
    }
}

// 每轮根据首字符选择识别函数，函数返回后继续处理下一个单词。
// 例如 "if x<=10#" 依次得到 if、x、<=、10、#。
std::vector<Token> Lexer::scanAll() {
    while (true) {
        skipWhitespace();

        const int currentChar = peek();

        if (currentChar == -1) {
            // 文件读完却没有 #：记录错误，并补一个结束单词。
            addError(line_, col_, "missing terminator '#'");
            addToken(TokClass::END, -1, "<EOF>", line_, col_);
            break;
        }

        if (currentChar == '#') {
            addToken(TokClass::END, -1, "#", line_, col_);
            advance();
            break; // '#' 之后一律不再扫描
        }

        if (isAlphaByte(currentChar)) {
            scanIdentifier();
        } 
        else if (isDigitByte(currentChar)) {
            scanNumber();
        } else {
            scanOperator();
        }
    }
    return tokens_;
}

int Lexer::peek(std::size_t k) const {
    if (pos_ + k >= src_.size()) return -1;
    return static_cast<unsigned char>(src_[pos_ + k]);
}//size_t是存数组小标的类型，无符号，非负


int Lexer::advance() {
    if (pos_ >= src_.size()) return -1;

    const int b = static_cast<unsigned char>(src_[pos_]);

    ++pos_;

    if (b == '\n') {
        ++line_;
        col_ = 1;
    } //读到换行，行加1，列归1
    else {
        ++col_; 
    }
    return b;
}

void Lexer::skipWhitespace() {
    while (true) {
        const int c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else {
            break;
        }
    }
}

//跳过块注释
bool Lexer::skipComment(int startLine, int startCol) {
    while (true) {
        const int c = peek();
        if (c == -1) {
            addError(startLine, startCol, "unterminated comment");
            return false;
        }
        if (c == '*' && peek(1) == '/') {
            advance();
            advance();
            return true;
        }
        advance();
    }
}

void Lexer::addToken(TokClass category, int value, std::string lexeme, int line, int col) {
    tokens_.push_back({category, value, std::move(lexeme), line, col});
}

void Lexer::addError(int line, int col, std::string message) {
    errors_.push_back({line, col, std::move(message)});
}

int Lexer::getOrAddIdentifier(const std::string& name) {
    for (std::size_t i = 0; i < identifiers_.size(); ++i) {
        if (identifiers_[i] == name) return static_cast<int>(i) + 1;
    }
    identifiers_.push_back(name);
    return static_cast<int>(identifiers_.size());
}

int Lexer::getOrAddConstant(long long value) {
    for (std::size_t i = 0; i < constants_.size(); ++i) {
        if (constants_[i] == value) return static_cast<int>(i) + 1;
    }
    constants_.push_back(value);
    return static_cast<int>(constants_.size());
}


void Lexer::scanIdentifier() {
    // 扫描会移动行列位置，因此先记住这个单词的起点。
    const int startLine = line_;
    const int startCol = col_;
    std::string lexeme;
    while (isAlphaNumByte(peek())) {
        lexeme.push_back(static_cast<char>(advance()));
    }
    // 最长匹配完成后再查关键字表
    for (const auto& keyword : keywordTable()) {
        if (keyword.lexeme == lexeme) {
            addToken(keyword.category, -1, std::move(lexeme), startLine, startCol);
            return;
        }
    }
    //不是关键字，加入标识符表
    const int index = getOrAddIdentifier(lexeme);
    addToken(TokClass::ID, index, std::move(lexeme), startLine, startCol);
}

void Lexer::scanNumber() {
    const int startLine = line_;
    const int startCol = col_;
    std::string lexeme;
    while (isDigitByte(peek())) {
        lexeme.push_back(static_cast<char>(advance()));
    }
    // 数字后紧跟字母：整个字母数字串都属于同一个错误词素，且不产生单词
    if (isAlphaByte(peek())) {
        while (isAlphaNumByte(peek())) {
            lexeme.push_back(static_cast<char>(advance()));
        }
        addError(startLine, startCol, "malformed number '" + lexeme + "'");
        return;
    }

    // 把数字串转换为数值
    // 一旦超过允许的上限就停止计算，避免继续乘 10 导致数值类型溢出。
    unsigned long long value = 0;
    bool overflow = false;

    for (const char ch : lexeme) {
        if (overflow) break;
        value = value * 10ULL + static_cast<unsigned long long>(ch - '0');

        if (value > kMaxConstant) overflow = true;//越界判断
    }

    if (overflow) {
        addError(startLine, startCol, "integer constant out of range '" + lexeme + "'");
        return;
    }

    const int index = getOrAddConstant(static_cast<long long>(value));
    addToken(TokClass::CONST, index, std::move(lexeme), startLine, startCol);
}


void Lexer::scanOperator() {
    const int startLine = line_;
    const int startCol = col_;
    const int currentChar = peek();

    TokClass category;
    // 先处理需要向后看一个字符的情况，例如 <、<=、<>。
    switch (currentChar) {
    case ':':
        advance();
        if (peek() == '=') {
            advance();
            addToken(TokClass::ASSIGN, -1, ":=", startLine, startCol);
        } else {
            addError(startLine, startCol, "expected '=' after ':'");
        }
        return;
    case '<':
        advance();
        if (peek() == '=') {
            advance();
            addToken(TokClass::LE, -1, "<=", startLine, startCol);
        } else if (peek() == '>') {
            advance();
            addToken(TokClass::NE, -1, "<>", startLine, startCol);
        } else {
            addToken(TokClass::LT, -1, "<", startLine, startCol);
        }
        return;
    case '>':
        advance();
        if (peek() == '=') {
            advance();
            addToken(TokClass::GE, -1, ">=", startLine, startCol);
        } else {
            addToken(TokClass::GT, -1, ">", startLine, startCol);
        }
        return;
    case '/':
        advance();
        if (peek() == '*') {
            advance();
            skipComment(startLine, startCol);
        } else {
            addToken(TokClass::SLASH, -1, "/", startLine, startCol);
        }
        return;
    // 单字符符号只需确定类别，最后统一取走字符并生成单词。
    case '+':
        category = TokClass::PLUS;
        break;
    case '-':
        category = TokClass::MINUS;
        break;
    case '*':
        category = TokClass::STAR;
        break;
    case '=':
        category = TokClass::EQ;
        break;
    case '(':
        category = TokClass::LPAREN;
        break;
    case ')':
        category = TokClass::RPAREN;
        break;
    case ';':
        category = TokClass::SEMI;
        break;
    default:
        // 错误恢复：跳过非法字符再返回，避免主循环卡在同一位置。
        advance();
        addError(startLine, startCol, "illegal character '" + describeByte(currentChar) + "'");
        return;
    }
    
    advance();
    addToken(category, -1, std::string(1, static_cast<char>(currentChar)), startLine, startCol);
}

const std::vector<FixedTokenEntry>& keywordTable() {
    static const std::vector<FixedTokenEntry> table = {
        {TokClass::KW_IF, "if"}, {TokClass::KW_THEN, "then"},
        {TokClass::KW_ELSE, "else"}, {TokClass::KW_BEGIN, "begin"}, {TokClass::KW_END, "end"}};
    return table;
}

const std::vector<FixedTokenEntry>& operatorTable() {
    static const std::vector<FixedTokenEntry> table = {
        {TokClass::ASSIGN, ":="}, {TokClass::PLUS, "+"}, {TokClass::MINUS, "-"},
        {TokClass::STAR, "*"}, {TokClass::SLASH, "/"}, {TokClass::LT, "<"},
        {TokClass::LE, "<="}, {TokClass::GT, ">"}, {TokClass::GE, ">="},
        {TokClass::EQ, "="}, {TokClass::NE, "<>"}, {TokClass::LPAREN, "("},
        {TokClass::RPAREN, ")"}, {TokClass::SEMI, ";"}};
    return table;
}
