#include "lexer.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef CONST
#undef CONST
#endif
#endif

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

const int kExitUsageOrIo = 2;//参数错误，打不开
const int kExitLexicalErrors = 1;//扫描成功，但是源码存在词法错误

fs::path pathFromArg(const std::string& arg) {
#ifdef _WIN32
    if (arg.empty()) return {};
    const int wideLen =
        MultiByteToWideChar(CP_ACP, 0, arg.data(), static_cast<int>(arg.size()), nullptr, 0);
    if (wideLen > 0) {
        std::wstring wide(static_cast<std::size_t>(wideLen), L'\0');
        MultiByteToWideChar(CP_ACP, 0, arg.data(), static_cast<int>(arg.size()), wide.data(),
                            wideLen);
        return fs::path(wide);
    }
#endif
    return fs::path(arg);
}

// 返回value（标识符和常数是下标，其他是-1用"-"占位）
std::string tokenValueText(const Token& token) {
    if (token.category == TokClass::ID || token.category == TokClass::CONST) {
        return std::to_string(token.value);
    }
    return "-";
}

//返回属性字例如if是（1，-）类别号+自身值
std::string tokenText(const Token& token) {
    return "(" + std::to_string(static_cast<int>(token.category)) + ", " + tokenValueText(token) + ")";
}

std::string errorText(const LexError& error) {
    return std::to_string(error.line) + ":" + std::to_string(error.col) + ": " + error.message;
}

//一次性写入整个文件，path是真实路径
bool writeWholeFile(const fs::path& path, const std::string& displayPath, const std::string& content,std::string& why) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);//二进制模式
    if (!out) {
        why = "无法打开输出文件: " + displayPath;
        return false;
    }//打开失败

    out << content;
    if (!out) {
        why = "无法写入输出文件: " + displayPath;
        return false;
    }//写入失败

    out.close();
    if (!out) {
        why = "无法关闭输出文件: " + displayPath;
        return false;
    }
    return true;
}

//一次性读整个文件
bool readWholeFile(const fs::path& path, const std::string& displayPath, std::string& content,
                   std::string& why) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        why = "无法打开源文件: " + displayPath;
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();//文件缓冲区指针，一次性读整个文件

    if (in.bad()) {
        why = "无法读取源文件: " + displayPath;
        return false;
    }
    content = buffer.str();
    return true;
}

//打印错误信息
int fail(const std::string& message) {
    std::cerr << message << "\n";
    return kExitUsageOrIo;
}

//打印帮助用法
int usage(const std::string& message) {
    std::cerr << message << "\n";
    std::cerr << "用法: mini_lexer.exe <source.mini> [-o <outdir>]\n";
    return kExitUsageOrIo;
}

} // namespace

int main(int argc, char** argv) {
    //  解析参数：源文件路径必填，-o 指定输出目录，默认是 out。
    // argc 是参数数量，argv 保存参数字符串；argv[0] 是程序名。
    const std::vector<std::string> args(argv, argv + argc);//argv转成vector

    if (args.size() < 2) return usage("错误: 缺少源文件路径参数");

    const std::string sourceText = args[1];//源文件路径
    std::string outDirText = "out";//输出默认路径

    for (std::size_t i = 2; i < args.size(); ++i) {
        if (args[i] == "-o") {
            if (i + 1 >= args.size()) return usage("错误: '-o' 后缺少输出目录参数");//-o后面必须还有参数
            outDirText = args[++i];//输出目录
        } else {
            return usage("错误: 未知参数: " + args[i]);
        }
    }

    //  把整个源文件读成字符串，并准备输出目录。
    const fs::path sourcePath = pathFromArg(sourceText);
    std::string source;
    std::string why;

    if (!readWholeFile(sourcePath, sourceText, source, why)) return fail("错误: " + why);//读整个源程序

    const fs::path outDir = pathFromArg(outDirText);
    std::error_code ec;//接收错误码
    fs::create_directories(outDir, ec);//创建目录

    if (ec && !fs::is_directory(outDir))//如果创建错误，且outDir不是已经存在的路径
     {
        return fail("错误: 无法创建输出目录: " + outDirText + " (" + ec.message() +
                    ")");
    }

    // 词法分析器把字符序列转换为单词序列，同时维护符号表和错误表。
    // std::move 将字符串内容交给 Lexer，避免复制；不改变扫描规则。
    Lexer lexer(std::move(source));
    const std::vector<Token> tokens = lexer.scanAll();
    const std::vector<LexError>& errors = lexer.errors();

    // 4. 把扫描结果转换成文本格式。
    std::string tokensText;
    std::string identifiersText;
    std::string constantsText;
    std::string keywordsText;
    std::string operatorsText;
    std::string errorsText;

    for (const Token& token : tokens) {
        tokensText += tokenText(token) + "\n";
    }
    for (std::size_t i = 0; i < lexer.identifiers().size(); ++i) {
        identifiersText += std::to_string(i + 1) + "\t" + lexer.identifiers()[i] + "\n";
    }
    for (std::size_t i = 0; i < lexer.constants().size(); ++i) {
        constantsText += std::to_string(i + 1) + "\t" + std::to_string(lexer.constants()[i]) + "\n";
    }
    for (const auto& keyword : keywordTable()) {
        keywordsText += std::to_string(static_cast<int>(keyword.category)) + "\t" + keyword.lexeme + "\n";
    }
    for (const auto& symbol : operatorTable()) {
        operatorsText += std::to_string(static_cast<int>(symbol.category)) + "\t" + symbol.lexeme + "\n";
    }
    for (const LexError& error : errors) {
        errorsText += errorText(error) + "\n";
    }

    // 5. 文件名和内容一一对应，用同一个循环完成写入和失败检查。
    struct Output {
        const char* name;
        const std::string* content;
    };
    const Output outputs[] = {{"tokens.txt", &tokensText},
                              {"identifiers.txt", &identifiersText},
                              {"constants.txt", &constantsText},
                              {"keywords.txt", &keywordsText},
                              {"operators.txt", &operatorsText},
                              {"errors.txt", &errorsText}};
    for (const Output& output : outputs) {
        const std::string displayPath = outDirText + "/" + output.name;
        if (!writeWholeFile(outDir / output.name, displayPath, *output.content, why)) {
            return fail("错误: " + why);
        }//写失败
    }

    // 6. 控制台额外显示单词原文和位置，方便对照源程序。
    for (const Token& token : tokens) {
        std::cout << token.line << ":" << token.col << "\t" << token.lexeme << "\t" << tokenText(token) << "\n";
    }
    std::cout << "tokens=" << tokens.size() << " identifiers=" << lexer.identifiers().size()
              << " constants=" << lexer.constants().size() << " errors=" << errors.size() << "\n";

    if (!errors.empty()) {
        for (const LexError& error : errors) {
            std::cerr << errorText(error) << "\n";
        }
        return kExitLexicalErrors;
    }
    return 0;
}
