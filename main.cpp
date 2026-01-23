#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <stack>
#include <iomanip>
#include <cctype>
#include <algorithm>
using namespace std;

void commentRemover()
{
    fstream fin("input/input.c");
    ofstream fout("commentRemoved/code.c");
    if (!fin.is_open() || !fout.is_open())
    {
        cout << "Error opening file!" << endl;
        return;
    }
    char c;
    enum State
    {
        NORMAL,
        IN_STRING,
        IN_CHAR,
        IN_SL_COMMENT,
        IN_ML_COMMENT
    };
    State state = NORMAL;
    while (fin.get(c))
    {
        if (state == NORMAL)
        {
            if (c == '/')
            {
                if (fin.peek() == '/')
                {
                    state = IN_SL_COMMENT;
                    fin.get(c);
                    continue;
                }
                else if (fin.peek() == '*')
                {
                    state = IN_ML_COMMENT;
                    fin.get(c);
                    continue;
                }
                else
                {
                    fout.put(c);
                }
            }
            else if (c == '"')
            {
                state = IN_STRING;
                fout.put(c);
            }
            else if (c == '\'')
            {
                state = IN_CHAR;
                fout.put(c);
            }
            else
            {
                fout.put(c);
            }
        }
        else if (state == IN_STRING)
        {
            fout.put(c);
            if (c == '\\')
            {
                if (fin.get(c))
                    fout.put(c);
            }
            else if (c == '"')
            {
                state = NORMAL;
            }
        }
        else if (state == IN_CHAR)
        {
            fout.put(c);
            if (c == '\\')
            {
                if (fin.get(c))
                    fout.put(c);
            }
            else if (c == '\'')
            {
                state = NORMAL;
            }
        }
        else if (state == IN_SL_COMMENT)
        {
            if (c == '\n')
            {
                fout.put('\n');
                state = NORMAL;
            }
        }
        else if (state == IN_ML_COMMENT)
        {
            if (c == '*' && fin.peek() == '/')
            {
                fin.get(c);
                state = NORMAL;
            }
        }
    }
    fin.close();
    fout.close();
    cout << "Step-1 :Comments removed successfully..";
    ;
}

static void printFileToTerminal(const string &path, const string &title)
{
    ifstream fin(path);
    if (!fin.is_open())
    {
        cout << "\n(" << title << ") Failed to open: " << path << endl;
        return;
    }

    cout << "\n\n=== " << title << " (" << path << ") ===\n";
    string line;
    while (getline(fin, line))
        cout << line << "\n";
    cout << "=== End " << title << " ===\n";
}
const string keywords[] = {"auto", "break", "case", "char", "const", "continue", "default", "do",
                           "double", "else", "enum", "extern", "float", "for", "goto", "if",
                           "int", "long", "register", "return", "short", "signed", "sizeof", "static",
                           "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while",
                           "inline", "restrict", "_Bool", "_Complex", "_Imaginary"};
const int keywordCount = sizeof(keywords) / sizeof(keywords[0]);

set<string> keywordSet, identifierSet, numConstSet, charStrConstSet, operatorSet, symbolSet, othersSet;
bool hasCompilationError = false;

static string normalizeAssignmentsToIdForm(const string &filePath);

bool isKeyword(const string &word)
{
    for (int i = 0; i < keywordCount; ++i)
        if (word == keywords[i])
            return true;
    return false;
}
bool isSymbol(char ch)
{
    string symbols = ";,{}()[]#:";
    return symbols.find(ch) != string::npos;
}
bool isIdentifier(const string &word)
{
    if (!isalpha(word[0]) && word[0] != '_')
        return false;
    for (char c : word)
        if (!isalnum(c) && c != '_')
            return false;
    return true;
}
bool isNumericConstant(const string &num)
{
    bool hasDecimal = false, hasExp = false;
    int i = 0;
    if (num[i] == '+' || num[i] == '-')
        i++;
    for (; i < num.size(); ++i)
    {
        if (isdigit(num[i]))
            continue;
        else if (num[i] == '.' && !hasDecimal && !hasExp)
            hasDecimal = true;
        else if ((num[i] == 'e' || num[i] == 'E') && !hasExp)
        {
            hasExp = true;
            if (i + 1 < num.size() && (num[i + 1] == '+' || num[i + 1] == '-'))
                i++;
        }
        else
            return false;
    }
    return true;
}
bool isCharOrStringConst(const string &token)
{
    if (token.size() >= 2)
    {
        if ((token.front() == '"' && token.back() == '"') || (token.front() == '\'' && token.back() == '\''))
            return true;
    }
    return false;
}
bool isOperatorChar(char ch)
{
    string opchars = "+-*/%=<>!&|^~";
    return opchars.find(ch) != string::npos;
}
void processToken(const string &tok)
{
    // cout << "Processing token: " << tok << endl;
    if (tok.empty())
        return;

    if (isKeyword(tok))
    {
        // cout << tok << "  - Recognized as Keyword" << endl;
        keywordSet.insert(tok);
    }
    else if (isIdentifier(tok))
    {
        // cout << tok << "  - Recognized as Identifier" << endl;
        identifierSet.insert(tok);
    }

    else if (isNumericConstant(tok))
    {
        // cout << tok << "  - Recognized as Numeric Constant" << endl;
        numConstSet.insert(tok);
    }

    else if (isCharOrStringConst(tok))
    {
        // cout << tok << "  - Recognized as Char/String Constant" << endl;
        charStrConstSet.insert(tok);
    }

    else
    {
        cout << "\n========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  ERROR: Invalid token '" << tok << "'" << endl;
        cout << "========================================" << endl;
        hasCompilationError = true;
    }
}
void tokenize(const string &code)
{
    string token;
    for (size_t i = 0; i < code.size(); ++i)
    {
        char ch = code[i];
        if (ch == '"' || ch == '\'')
        {
            char quote = ch;
            string lit;
            lit += ch;
            i++;
            while (i < code.size())
            {
                lit += code[i];
                if (code[i] == quote && lit[lit.size() - 2] != '\\')
                    break;
                i++;
            }
            charStrConstSet.insert(lit);
            token.clear();
        }
        else if (isOperatorChar(ch))
        {
            string op(1, ch);
            if (i + 1 < code.size())
            {
                string two = op + code[i + 1];
                if (two == "++" || two == "--" || two == "==" || two == "!=" || two == ">=" || two == "<=" ||
                    two == "&&" || two == "||" || two == ">>" || two == "<<")
                {
                    operatorSet.insert(two);
                    i++;
                    continue;
                }
            }
            operatorSet.insert(op);
        }
        else if (isSymbol(ch))
        {
            symbolSet.insert(string(1, ch));
            processToken(token);
            token.clear();
        }
        else if (isspace(ch))
        {
            processToken(token);
            token.clear();
        }
        else
            token += ch;
    }
    processToken(token);
}
void printTokens()
{
    ofstream tokensFile("output/tokens.txt");
    if (!tokensFile.is_open())
    {
        cerr << "Error creating output/tokens.txt file!" << endl;
        return;
    }

    // cout << "Step-2 :Tokenizer \n";

    auto printTo = [&](ostream &out)
    {
        out << "Step-2 :Tokenizer :\n";
        out << "Table of Tokens:\n";
        out << left << setw(30) << "Token Type" << "| Token(s)" << endl;
        out << string(60, '-') << endl;

        auto printSet = [&](string name, const set<string> &s)
        {
            out << left << setw(30) << name << "| ";
            for (auto &x : s)
                out << x << " ";
            out << endl;
        };

        printSet("Keywords", keywordSet);
        printSet("Identifiers", identifierSet);
        printSet("Numeric Constants", numConstSet);
        printSet("Char/String Constants", charStrConstSet);
        printSet("Operators", operatorSet);
        printSet("Symbols", symbolSet);
        printSet("Others", othersSet);
    };

    printTo(cout);
    cout << endl;
    printTo(tokensFile);

    string normalized = normalizeAssignmentsToIdForm("commentRemoved/code.c");
    if (!normalized.empty() && !hasCompilationError)
    {
        tokensFile << "\nTokenization :\n";
        tokensFile << normalized << "\n";
        cout << "\nTokenization :\n";
        cout << normalized << "\n";
    }

    tokensFile.close();
}

void tokenizer()
{
    ifstream file("commentRemoved/code.c");
    if (!file.is_open())
    {
        cout << "Error: File is not found or Comment Removing Unsucessfull" << endl;
        return;
    }
    stringstream buffer;
    buffer << file.rdbuf();
    tokenize(buffer.str());
    printTokens();
}
void leftRecursionRemover()
{
    ifstream inputFile("cfg/grammar.txt");
    if (!inputFile.is_open())
    {
        cerr << "Error opening cfg/grammar.txt file!" << endl;
        return;
    }

    vector<string> lhs, rhs;
    string line;

    while (getline(inputFile, line))
    {
        if (line.empty())
            continue;

        size_t pos = line.find("->");
        if (pos != string::npos)
        {
            lhs.push_back(line.substr(0, pos));
            rhs.push_back(line.substr(pos + 2));
        }
    }
    inputFile.close();

    int n = lhs.size();
    if (n == 0)
    {
        cerr << "No productions found in cfg/grammar.txt!" << endl;
        return;
    }

    ofstream newCfg("cfg/afterRemovingLeftRecursion.txt");
    if (!newCfg)
    {
        cerr << "Error opening file!" << endl;
        return;
    }

    ostringstream transformedGrammar;

    auto normalizeGrammarAlt = [&](string s) -> string
    {
        s.erase(remove_if(s.begin(), s.end(), [](unsigned char c)
                          { return isspace(c) != 0; }),
                s.end());

        for (size_t pos = 0; (pos = s.find("id", pos)) != string::npos;)
        {
            s.replace(pos, 2, "i");
            pos += 1;
        }
        for (size_t pos = 0; (pos = s.find("num", pos)) != string::npos;)
        {
            s.replace(pos, 3, "n");
            pos += 1;
        }
        if (s == "ε")
            s = "@";
        return s;
    };

    map<string, char> primeSymbols;
    char nextSymbol = 'X';

    for (int i = 0; i < n; i++)
    {
        string A = lhs[i];
        string right = rhs[i];
        vector<string> alpha, beta;
        stringstream ss(right);
        string token;
        while (getline(ss, token, '|'))
        {
            token = normalizeGrammarAlt(token);
            if (token.empty())
                continue;
            if (token[0] == A[0])
                alpha.push_back(token.substr(1));
            else
                beta.push_back(token);
        }

        if (alpha.empty())
        {
            const string prod = normalizeGrammarAlt(A) + "->" + normalizeGrammarAlt(right);
            newCfg << prod << endl;
            transformedGrammar << prod << '\n';
        }
        else
        {
            char Aprime;
            if (primeSymbols.find(A) == primeSymbols.end())
            {
                Aprime = nextSymbol++;
                primeSymbols[A] = Aprime;
            }
            else
            {
                Aprime = primeSymbols[A];
            }

            string prodA = normalizeGrammarAlt(A) + "->";
            newCfg << prodA;
            transformedGrammar << prodA;
            for (size_t j = 0; j < beta.size(); j++)
            {
                newCfg << beta[j] << Aprime;
                transformedGrammar << beta[j] << Aprime;
                if (j != beta.size() - 1)
                {
                    newCfg << "|";
                    transformedGrammar << "|";
                }
            }
            newCfg << endl;
            transformedGrammar << '\n';

            string prodAprime;
            prodAprime += Aprime;
            prodAprime += "->";
            newCfg << prodAprime;
            transformedGrammar << prodAprime;
            for (size_t j = 0; j < alpha.size(); j++)
            {
                newCfg << alpha[j] << Aprime << "|";
                transformedGrammar << alpha[j] << Aprime << "|";
            }
            newCfg << "@" << endl;
            transformedGrammar << "@\n";
        }
    }

    newCfg.close();
    cout << "Step-3: Syntax and Semantic Analysis" << endl;
    cout << "\nAfter Removing Left Recursion:\n";
    cout << transformedGrammar.str();
}

struct ThreeAddressCode
{
    string op;
    string arg1;
    string arg2;
    string result;
};

vector<ThreeAddressCode> tacList;
map<string, int> symbolTable;
int tempCounter = 0;
int registerCounter = 0;

string newTemp()
{
    return "t" + to_string(tempCounter++);
}

string newRegister()
{
    return "R" + to_string(registerCounter++);
}

static inline void trimInPlace(string &s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos)
    {
        s.clear();
        return;
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    s = s.substr(start, end - start + 1);
}

static bool isImmediateNumber(const string &s)
{
    if (s.empty())
        return false;
    size_t i = 0;
    if (s[i] == '+' || s[i] == '-')
        i++;
    bool anyDigit = false;
    for (; i < s.size(); i++)
    {
        if (!isdigit(static_cast<unsigned char>(s[i])))
            return false;
        anyDigit = true;
    }
    return anyDigit;
}

static vector<string> tokenizeExpression(const string &expr)
{
    vector<string> tokens;
    size_t i = 0;
    auto pushOp = [&](const string &op)
    { tokens.push_back(op); };

    while (i < expr.size())
    {
        char ch = expr[i];
        if (isspace(static_cast<unsigned char>(ch)))
        {
            i++;
            continue;
        }

        if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
        {
            string id;
            id += ch;
            i++;
            while (i < expr.size())
            {
                char c2 = expr[i];
                if (isalnum(static_cast<unsigned char>(c2)) || c2 == '_')
                {
                    id += c2;
                    i++;
                }
                else
                    break;
            }
            tokens.push_back(id);
            continue;
        }

        if (isdigit(static_cast<unsigned char>(ch)))
        {
            string num;
            num += ch;
            i++;
            while (i < expr.size() && isdigit(static_cast<unsigned char>(expr[i])))
            {
                num += expr[i];
                i++;
            }
            tokens.push_back(num);
            continue;
        }

        if (ch == '(' || ch == ')')
        {
            tokens.push_back(string(1, ch));
            i++;
            continue;
        }

        if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%')
        {
            string op(1, ch);

            if ((ch == '+' || ch == '-') && (tokens.empty() || tokens.back() == "(" || tokens.back() == "+" ||
                                             tokens.back() == "-" || tokens.back() == "*" || tokens.back() == "/" ||
                                             tokens.back() == "%" || tokens.back() == "u+" || tokens.back() == "u-"))
            {
                pushOp(ch == '+' ? "u+" : "u-");
            }
            else
            {
                pushOp(op);
            }

            i++;
            continue;
        }

        string bad(1, ch);
        cout << "\n========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  ERROR: Invalid character in expression " << bad << "'" << endl;
        cout << "========================================" << endl;
        hasCompilationError = true;
        i++;
    }

    return tokens;
}

struct ExprToken
{
    enum Kind
    {
        ID,
        NUM,
        OP,
        ASSIGN,
        LPAREN,
        RPAREN
    } kind;
    string text;
    int pos = 0;

    ExprToken() = default;
    ExprToken(Kind k, string t, int p) : kind(k), text(std::move(t)), pos(p) {}
};

struct SyntaxError
{
    string message;
    int pos = 0;
};

static vector<ExprToken> tokenizeAbstractIdNumExpr(const string &expr, SyntaxError &err)
{
    vector<ExprToken> tokens;
    int i = 0;
    while (i < (int)expr.size())
    {
        char ch = expr[i];
        if (isspace(static_cast<unsigned char>(ch)))
        {
            i++;
            continue;
        }

        if (ch == 'i')
        {
            tokens.emplace_back(ExprToken::ID, "id", i);
            i++;
            continue;
        }
        if (ch == 'n')
        {
            tokens.emplace_back(ExprToken::NUM, "num", i);
            i++;
            continue;
        }

        if (ch == '=')
        {
            tokens.emplace_back(ExprToken::ASSIGN, "=", i);
            i++;
            continue;
        }

        if (i + 2 <= (int)expr.size() && expr.substr(i, 2) == "id")
        {
            tokens.emplace_back(ExprToken::ID, "id", i);
            i += 2;
            continue;
        }
        if (i + 3 <= (int)expr.size() && expr.substr(i, 3) == "num")
        {
            tokens.emplace_back(ExprToken::NUM, "num", i);
            i += 3;
            continue;
        }

        if (ch == '(')
        {
            tokens.emplace_back(ExprToken::LPAREN, "(", i);
            i++;
            continue;
        }
        if (ch == ')')
        {
            tokens.emplace_back(ExprToken::RPAREN, ")", i);
            i++;
            continue;
        }

        if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%')
        {
            tokens.emplace_back(ExprToken::OP, string(1, ch), i);
            i++;
            continue;
        }

        err.message = string("Invalid character '") + ch + "'";
        err.pos = i;
        tokens.clear();
        return tokens;
    }
    return tokens;
}

static bool validateExprTokens(const vector<ExprToken> &tokens, SyntaxError &err)
{

    bool expectOperand = true;
    int parenDepth = 0;

    for (size_t idx = 0; idx < tokens.size(); idx++)
    {
        const auto &t = tokens[idx];

        if (expectOperand)
        {
            if (t.kind == ExprToken::OP && (t.text == "+" || t.text == "-"))
            {
                continue;
            }
            if (t.kind == ExprToken::ID || t.kind == ExprToken::NUM)
            {
                expectOperand = false;
                continue;
            }
            if (t.kind == ExprToken::LPAREN)
            {
                parenDepth++;
                continue;
            }
            if (t.kind == ExprToken::RPAREN)
            {
                err.message = "Unexpected ')'";
                err.pos = t.pos;
                return false;
            }
            if (t.kind == ExprToken::ASSIGN)
            {
                err.message = "Unexpected '='";
                err.pos = t.pos;
                return false;
            }
            if (t.kind == ExprToken::OP)
            {
                err.message = string("Expected an operand but found '") + t.text + "'";
                err.pos = t.pos;
                return false;
            }
        }
        else
        {
            if (t.kind == ExprToken::OP)
            {
                expectOperand = true;
                continue;
            }
            if (t.kind == ExprToken::RPAREN)
            {
                if (parenDepth == 0)
                {
                    err.message = "Unmatched ')'";
                    err.pos = t.pos;
                    return false;
                }
                parenDepth--;

                continue;
            }
            if (t.kind == ExprToken::LPAREN)
            {
                err.message = "Missing operator before '('";
                err.pos = t.pos;
                return false;
            }
            if (t.kind == ExprToken::ASSIGN)
            {
                err.message = "Unexpected '='";
                err.pos = t.pos;
                return false;
            }
            if (t.kind == ExprToken::ID || t.kind == ExprToken::NUM)
            {
                err.message = string("Missing operator before '") + t.text + "'";
                err.pos = t.pos;
                return false;
            }
        }
    }

    if (expectOperand)
    {
        err.message = "Expression ends unexpectedly (missing operand)";
        err.pos = tokens.empty() ? 0 : (tokens.back().pos + (int)tokens.back().text.size());
        return false;
    }
    if (parenDepth != 0)
    {
        err.message = "Unmatched '('";
        err.pos = tokens.empty() ? 0 : tokens.back().pos;
        return false;
    }
    return true;
}

static bool validateStatementOrExprTokens(const vector<ExprToken> &tokens, SyntaxError &err)
{

    int eqPos = -1;
    for (int i = 0; i < (int)tokens.size(); i++)
    {
        if (tokens[i].kind == ExprToken::ASSIGN)
        {
            if (eqPos != -1)
            {
                err.message = "Multiple '=' in statement";
                err.pos = tokens[i].pos;
                return false;
            }
            eqPos = i;
        }
    }

    if (eqPos == -1)
        return validateExprTokens(tokens, err);

    if (eqPos == 0)
    {
        err.message = "Missing identifier before '='";
        err.pos = tokens[eqPos].pos;
        return false;
    }
    if (eqPos != 1 || tokens[0].kind != ExprToken::ID)
    {
        err.message = "Left side of assignment must be a single identifier";
        err.pos = tokens[0].pos;
        return false;
    }
    if (eqPos + 1 >= (int)tokens.size())
    {
        err.message = "Missing expression after '='";
        err.pos = tokens[eqPos].pos + 1;
        return false;
    }

    vector<ExprToken> rhs(tokens.begin() + eqPos + 1, tokens.end());
    return validateExprTokens(rhs, err);
}

static string prettyTerminal(char c)
{
    if (c == 'i')
        return "id";
    if (c == 'n')
        return "num";
    if (c == '$')
        return "$";
    return string(1, c);
}

static bool semanticAnalysisArithmeticOnly(const string &filePath)
{
    ifstream fin(filePath);
    if (!fin.is_open())
    {
        cerr << "SEMANTIC ERROR: Failed to open " << filePath << endl;
        return false;
    }

    set<string> declared;
    string line;
    int lineNo = 0;

    auto printLineCaret = [&](int caretPos)
    {
        cout << "  Line:   " << line << endl;
        cout << "          ";
        for (int i = 0; i < caretPos; i++)
            cout << ' ';
        cout << "^" << endl;
    };

    auto scanIdentifiers = [&](const string &s) -> vector<pair<string, int>>
    {
        vector<pair<string, int>> ids;
        for (int i = 0; i < (int)s.size();)
        {
            char ch = s[i];
            if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
            {
                int start = i;
                string name;
                name += ch;
                i++;
                while (i < (int)s.size())
                {
                    char c2 = s[i];
                    if (isalnum(static_cast<unsigned char>(c2)) || c2 == '_')
                    {
                        name += c2;
                        i++;
                    }
                    else
                        break;
                }
                ids.push_back({name, start});
            }
            else
            {
                i++;
            }
        }
        return ids;
    };

    auto isArithmeticExpr = [&](const string &expr, int &badPos, string &why) -> bool
    {
        for (int i = 0; i < (int)expr.size(); i++)
        {
            if (expr[i] == '"' || expr[i] == '\'')
            {
                badPos = i;
                why = "Type error: string/char literal in arithmetic expression";
                return false;
            }
        }

        for (int i = 0; i < (int)expr.size(); i++)
        {
            char ch = expr[i];
            if (isspace(static_cast<unsigned char>(ch)) || isalnum(static_cast<unsigned char>(ch)) || ch == '_')
                continue;
            if (ch == '(' || ch == ')' || ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%')
                continue;
            badPos = i;
            why = string("Invalid character '") + ch + "' in expression";
            return false;
        }
        return true;
    };

    while (getline(fin, line))
    {
        lineNo++;
        if (line.empty() || line.find("#include") != string::npos)
            continue;

        string raw = line;

        raw.erase(remove(raw.begin(), raw.end(), ';'), raw.end());
        trimInPlace(raw);
        if (raw.empty())
            continue;

        if (raw.find("int ") != string::npos)
        {
            size_t pos = raw.find("int ");
            string rest = raw.substr(pos + 4);
            stringstream ss(rest);
            string item;
            while (getline(ss, item, ','))
            {
                trimInPlace(item);
                if (item.empty())
                    continue;

                size_t eqPos = item.find('=');
                string varPart = (eqPos == string::npos) ? item : item.substr(0, eqPos);
                trimInPlace(varPart);
                if (varPart.empty())
                    continue;

                // Extract identifier
                string var;
                for (int i = 0; i < (int)varPart.size(); i++)
                {
                    char ch = varPart[i];
                    if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
                    {
                        var += ch;
                        i++;
                        while (i < (int)varPart.size() &&
                               (isalnum(static_cast<unsigned char>(varPart[i])) || varPart[i] == '_'))
                        {
                            var += varPart[i];
                            i++;
                        }
                        break;
                    }
                }
                if (var.empty())
                    continue;

                if (declared.count(var))
                {
                    cout << "\nSEMANTIC ERROR (line " << lineNo << "): duplicate declaration of '" << var << "'"
                         << endl;
                    printLineCaret((int)(raw.find(var)));
                    return false;
                }
                declared.insert(var);

                if (eqPos != string::npos)
                {
                    string rhs = item.substr(eqPos + 1);
                    trimInPlace(rhs);
                    if (!rhs.empty())
                    {
                        int badPos = 0;
                        string why;
                        if (!isArithmeticExpr(rhs, badPos, why))
                        {
                            cout << "\nSEMANTIC ERROR (line " << lineNo << "): " << why << endl;
                            printLineCaret((int)(raw.find(rhs)) + badPos);
                            return false;
                        }

                        for (auto &p : scanIdentifiers(rhs))
                        {
                            const string &name = p.first;
                            if (name == "int")
                                continue;
                            if (!declared.count(name))
                            {
                                cout << "\nSEMANTIC ERROR (line " << lineNo << "): '" << name << "' not declared"
                                     << endl;
                                printLineCaret((int)(raw.find(rhs)) + p.second);
                                return false;
                            }
                        }
                    }
                }
            }
            continue;
        }

        size_t eqPos = raw.find('=');
        if (eqPos != string::npos && raw.find("==") == string::npos)
        {
            string lhs = raw.substr(0, eqPos);
            string rhs = raw.substr(eqPos + 1);
            trimInPlace(lhs);
            trimInPlace(rhs);

            string var;
            for (int i = 0; i < (int)lhs.size(); i++)
            {
                char ch = lhs[i];
                if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
                {
                    var += ch;
                    i++;
                    while (i < (int)lhs.size() && (isalnum(static_cast<unsigned char>(lhs[i])) || lhs[i] == '_'))
                    {
                        var += lhs[i];
                        i++;
                    }
                    break;
                }
            }

            if (!var.empty() && !declared.count(var))
            {
                cout << "\nSEMANTIC ERROR (line " << lineNo << "): assignment to undeclared variable '" << var << "'"
                     << endl;
                printLineCaret((int)(raw.find(var)));
                return false;
            }

            int badPos = 0;
            string why;
            if (!isArithmeticExpr(rhs, badPos, why))
            {
                cout << "\nSEMANTIC ERROR (line " << lineNo << "): " << why << endl;
                printLineCaret((int)(raw.find(rhs)) + badPos);
                return false;
            }

            for (auto &p : scanIdentifiers(rhs))
            {
                const string &name = p.first;
                if (name == "int")
                    continue;
                if (!declared.count(name))
                {
                    cout << "\nSEMANTIC ERROR (line " << lineNo << "): '" << name << "' not declared" << endl;
                    printLineCaret((int)(raw.find(rhs)) + p.second);
                    return false;
                }
            }
        }
    }

    return true;
}

static string normalizeAssignmentsToIdForm(const string &filePath)
{
    ifstream fin(filePath);
    if (!fin.is_open())
        return "";

    map<string, string> idMap;
    int idCounter = 1;

    auto getId = [&](const string &name) -> string
    {
        auto it = idMap.find(name);
        if (it != idMap.end())
            return it->second;
        string id = "id" + to_string(idCounter++);
        idMap[name] = id;
        return id;
    };

    auto normalizeExpr = [&](const string &rhs) -> string
    {
        vector<string> toks;
        toks.reserve(rhs.size());

        size_t i = 0;
        auto pushOp = [&](const string &op)
        { toks.push_back(op); };

        while (i < rhs.size())
        {
            char ch = rhs[i];
            if (isspace(static_cast<unsigned char>(ch)))
            {
                i++;
                continue;
            }

            if (ch == '"' || ch == '\'')
                return "";

            if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
            {
                string id;
                id += ch;
                i++;
                while (i < rhs.size())
                {
                    char c2 = rhs[i];
                    if (isalnum(static_cast<unsigned char>(c2)) || c2 == '_')
                    {
                        id += c2;
                        i++;
                    }
                    else
                        break;
                }
                toks.push_back(id);
                continue;
            }

            if (isdigit(static_cast<unsigned char>(ch)))
            {
                string num;
                num += ch;
                i++;
                while (i < rhs.size() && isdigit(static_cast<unsigned char>(rhs[i])))
                {
                    num += rhs[i];
                    i++;
                }
                toks.push_back(num);
                continue;
            }

            if (ch == '(' || ch == ')')
            {
                toks.push_back(string(1, ch));
                i++;
                continue;
            }

            if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%')
            {
                if ((ch == '+' || ch == '-') && (toks.empty() || toks.back() == "(" || toks.back() == "+" ||
                                                 toks.back() == "-" || toks.back() == "*" || toks.back() == "/" ||
                                                 toks.back() == "%" || toks.back() == "u+" || toks.back() == "u-"))
                {
                    pushOp(ch == '+' ? "u+" : "u-");
                }
                else
                {
                    pushOp(string(1, ch));
                }
                i++;
                continue;
            }

            return "";
        }

        string out;
        out.reserve(rhs.size());

        for (const auto &t : toks)
        {
            if (t == "u+")
            {
                out += "+";
                continue;
            }
            if (t == "u-")
            {
                out += "-";
                continue;
            }
            if (t == "+" || t == "-" || t == "*" || t == "/" || t == "%" || t == "(" || t == ")")
            {
                out += t;
                continue;
            }
            if (!t.empty() && (isalpha(static_cast<unsigned char>(t[0])) || t[0] == '_'))
                out += getId(t);
            else
                out += t;
        }
        return out;
    };

    string line;
    vector<string> parts;
    while (getline(fin, line))
    {
        if (line.empty() || line.find("#include") != string::npos)
            continue;

        line.erase(remove(line.begin(), line.end(), ';'), line.end());
        trimInPlace(line);
        if (line.empty())
            continue;

        if (line.find("int ") != string::npos && line.find('=') == string::npos && line.find('(') != string::npos)
            continue;

        auto extractIdentifier = [&](const string &s) -> string
        {
            if (s.empty())
                return "";
            size_t i = 0;
            while (i < s.size() && isspace(static_cast<unsigned char>(s[i])))
                i++;
            if (i >= s.size())
                return "";
            if (!(isalpha(static_cast<unsigned char>(s[i])) || s[i] == '_'))
                return "";
            size_t start = i;
            i++;
            while (i < s.size() && (isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_'))
                i++;
            return s.substr(start, i - start);
        };

        if (line.find("int ") != string::npos)
        {
            size_t pos = line.find("int ");
            string rest = line.substr(pos + 4);
            stringstream ss(rest);
            string item;
            while (getline(ss, item, ','))
            {
                trimInPlace(item);
                if (item.empty())
                    continue;
                size_t eqPos = item.find('=');
                string var =
                    (eqPos == string::npos) ? extractIdentifier(item) : extractIdentifier(item.substr(0, eqPos));
                if (var.empty())
                    continue;
                if (eqPos != string::npos)
                {
                    string rhs = item.substr(eqPos + 1);
                    trimInPlace(rhs);
                    if (!rhs.empty())
                    {
                        string norm = normalizeExpr(rhs);
                        if (!norm.empty())
                            parts.push_back(getId(var) + "=" + norm);
                    }
                }
            }
            continue;
        }

        size_t eqPos = line.find('=');
        if (eqPos != string::npos)
        {
            string lhs = extractIdentifier(line.substr(0, eqPos));
            string rhs = line.substr(eqPos + 1);
            trimInPlace(lhs);
            trimInPlace(rhs);
            if (!lhs.empty() && !rhs.empty())
            {
                string norm = normalizeExpr(rhs);
                if (!norm.empty())
                    parts.push_back(getId(lhs) + "=" + norm);
            }
        }
    }

    string out;
    for (size_t i = 0; i < parts.size(); i++)
    {
        if (i)
            out += ",";
        out += parts[i];
    }
    return out;
}

static bool isOperatorToken(const string &t)
{
    return t == "+" || t == "-" || t == "*" || t == "/" || t == "%" || t == "u+" || t == "u-";
}

static int precedenceOf(const string &op)
{
    if (op == "u+" || op == "u-")
        return 3;
    if (op == "*" || op == "/" || op == "%")
        return 2;
    if (op == "+" || op == "-")
        return 1;
    return 0;
}

static bool isRightAssociative(const string &op)
{
    return op == "u+" || op == "u-";
}

static bool infixToPostfix(const vector<string> &tokens, vector<string> &outPostfix)
{
    outPostfix.clear();
    vector<string> ops;

    for (const auto &t : tokens)
    {
        if (t == "(")
        {
            ops.push_back(t);
        }
        else if (t == ")")
        {
            bool foundL = false;
            while (!ops.empty())
            {
                string top = ops.back();
                ops.pop_back();
                if (top == "(")
                {
                    foundL = true;
                    break;
                }
                outPostfix.push_back(top);
            }
            if (!foundL)
            {
                cout << "\nParsing Error: Mismatched parentheses in expression" << endl;
                hasCompilationError = true;
                return false;
            }
        }
        else if (isOperatorToken(t))
        {
            while (!ops.empty() && isOperatorToken(ops.back()))
            {
                const string &top = ops.back();
                int pTop = precedenceOf(top);
                int pCur = precedenceOf(t);
                if ((isRightAssociative(t) && pCur < pTop) || (!isRightAssociative(t) && pCur <= pTop))
                {
                    outPostfix.push_back(top);
                    ops.pop_back();
                }
                else
                {
                    break;
                }
            }
            ops.push_back(t);
        }
        else
        {
            // Operand
            outPostfix.push_back(t);
        }
    }

    while (!ops.empty())
    {
        if (ops.back() == "(")
        {
            cout << "\nParsing Error: Mismatched parentheses in expression" << endl;
            hasCompilationError = true;
            return false;
        }
        outPostfix.push_back(ops.back());
        ops.pop_back();
    }

    return true;
}

static string emitTacForExpression(const string &expr, ofstream &tacFile)
{
    string rhs = expr;
    trimInPlace(rhs);
    if (rhs.empty())
        return "";

    vector<string> tokens = tokenizeExpression(rhs);
    if (hasCompilationError)
        return "";

    vector<string> postfix;
    if (!infixToPostfix(tokens, postfix))
        return "";

    vector<string> st;
    for (const auto &t : postfix)
    {
        if (!isOperatorToken(t))
        {
            st.push_back(t);
            continue;
        }

        if (t == "u+" || t == "u-")
        {
            if (st.empty())
            {
                cout << "\nParsing Error: Missing operand for unary operator" << endl;
                hasCompilationError = true;
                return "";
            }
            string a = st.back();
            st.pop_back();

            if (t == "u+")
            {
                st.push_back(a);
                continue;
            }

            string temp = newTemp();
            ThreeAddressCode tac;
            tac.op = "u-";
            tac.arg1 = a;
            tac.arg2 = "";
            tac.result = temp;
            tacList.push_back(tac);
            tacFile << temp << " = -" << a << endl;
            cout << temp << " = -" << a << endl;
            st.push_back(temp);
            continue;
        }

        if (st.size() < 2)
        {
            cout << "\nParsing Error: Missing operand for operator '" << t << "'" << endl;
            hasCompilationError = true;
            return "";
        }

        string b = st.back();
        st.pop_back();
        string a = st.back();
        st.pop_back();

        string temp = newTemp();
        ThreeAddressCode tac;
        tac.op = t;
        tac.arg1 = a;
        tac.arg2 = b;
        tac.result = temp;
        tacList.push_back(tac);
        tacFile << temp << " = " << a << " " << t << " " << b << endl;
        cout << temp << " = " << a << " " << t << " " << b << endl;
        st.push_back(temp);
    }

    if (st.size() != 1)
    {
        cout << "\nParsing Error: Invalid expression" << endl;
        hasCompilationError = true;
        return "";
    }

    return st.back();
}

string generateParsingInput()
{
    ifstream codeFile("commentRemoved/code.c");
    if (!codeFile.is_open())
    {
        cerr << "Error opening code.c file!" << endl;
        return "";
    }

    string parsingInput = "";
    string line;

    auto rhsToParsableForm = [&](const string &rhsRaw) -> string
    {
        string rhs = rhsRaw;
        trimInPlace(rhs);
        string parsableForm;
        for (size_t i = 0; i < rhs.size(); i++)
        {
            char ch = rhs[i];
            if (isalpha(static_cast<unsigned char>(ch)) || ch == '_')
            {
                parsableForm += 'i';
                while (i + 1 < rhs.size() && (isalnum(static_cast<unsigned char>(rhs[i + 1])) || rhs[i + 1] == '_'))
                    i++;
            }
            else if (isdigit(static_cast<unsigned char>(ch)))
            {
                parsableForm += 'n';
                while (i + 1 < rhs.size() && isdigit(static_cast<unsigned char>(rhs[i + 1])))
                    i++;
            }
            else if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%')
            {
                parsableForm += ch;
            }
            else if (ch == '(' || ch == ')')
            {
                parsableForm += ch;
            }
            else
            {
            }
        }
        return parsableForm;
    };

    while (getline(codeFile, line))
    {
        if (line.empty() || line.find("#include") != string::npos)
            continue;

        line.erase(remove(line.begin(), line.end(), ';'), line.end());
        trimInPlace(line);

        if (line.find("int ") != string::npos)
        {
            size_t pos = line.find("int ");
            string rest = line.substr(pos + 4);
            stringstream ss(rest);
            string item;
            while (getline(ss, item, ','))
            {
                trimInPlace(item);
                size_t eqPos = item.find('=');
                if (eqPos == string::npos)
                    continue;
                string rhs = item.substr(eqPos + 1);
                string parsableForm = rhsToParsableForm(rhs);
                if (!parsableForm.empty())
                {
                    if (!parsingInput.empty())
                        parsingInput += "|";
                    parsingInput += string("i=") + parsableForm;
                }
            }
            continue;
        }

        if (line.find('=') != string::npos)
        {
            size_t eqPos = line.find('=');
            string rhs = line.substr(eqPos + 1);
            string parsableForm = rhsToParsableForm(rhs);
            if (!parsableForm.empty())
            {
                if (!parsingInput.empty())
                    parsingInput += "|";
                parsingInput += string("i=") + parsableForm;
            }
        }
    }

    codeFile.close();

    if (parsingInput.empty())
        parsingInput = "i=n";

    return parsingInput;
}

void generateThreeAddressCode()
{
    ifstream codeFile("commentRemoved/code.c");
    if (!codeFile.is_open())
    {
        cerr << "Error opening code.c file!" << endl;
        return;
    }

    ofstream tacFile("output/threeAddressCode.txt");
    if (!tacFile.is_open())
    {
        cerr << "Error creating threeAddressCode.txt file!" << endl;
        return;
    }

    string line;
    tacList.clear();
    tempCounter = 0;

    cout << "  - Generating Three Address Code..." << endl;
    cout << endl;

    while (getline(codeFile, line))
    {
        if (line.empty() || line.find("#include") != string::npos)
            continue;

        if (line.find("int ") != string::npos)
        {
            size_t pos = line.find("int ");
            string rest = line.substr(pos + 4);

            rest.erase(remove(rest.begin(), rest.end(), ';'), rest.end());

            stringstream ss(rest);
            string token;
            while (getline(ss, token, ','))
            {

                token.erase(0, token.find_first_not_of(" \t"));
                token.erase(token.find_last_not_of(" \t") + 1);

                size_t eqPos = token.find('=');
                if (eqPos != string::npos)
                {
                    string var = token.substr(0, eqPos);
                    string val = token.substr(eqPos + 1);

                    var.erase(0, var.find_first_not_of(" \t"));
                    var.erase(var.find_last_not_of(" \t") + 1);
                    val.erase(0, val.find_first_not_of(" \t"));
                    val.erase(val.find_last_not_of(" \t") + 1);

                    symbolTable[var] = 0;

                    string exprResult = emitTacForExpression(val, tacFile);
                    if (hasCompilationError)
                    {
                        codeFile.close();
                        tacFile.close();
                        return;
                    }

                    if (exprResult.empty())
                        exprResult = val;

                    ThreeAddressCode tac2;
                    tac2.op = "=";
                    tac2.arg1 = exprResult;
                    tac2.arg2 = "";
                    tac2.result = var;
                    tacList.push_back(tac2);
                    tacFile << var << " = " << exprResult << endl;
                    cout << var << " = " << exprResult << endl;
                }
                else
                {

                    symbolTable[token] = 0;
                }
            }
        }

        else if (line.find('=') != string::npos)
        {

            line.erase(remove(line.begin(), line.end(), ';'), line.end());
            line.erase(0, line.find_first_not_of(" \t"));
            line.erase(line.find_last_not_of(" \t") + 1);

            size_t eqPos = line.find('=');
            string lhs = line.substr(0, eqPos);
            string rhs = line.substr(eqPos + 1);

            lhs.erase(0, lhs.find_first_not_of(" \t"));
            lhs.erase(lhs.find_last_not_of(" \t") + 1);
            rhs.erase(0, rhs.find_first_not_of(" \t"));
            rhs.erase(rhs.find_last_not_of(" \t") + 1);

            string exprResult = emitTacForExpression(rhs, tacFile);
            if (hasCompilationError)
            {
                codeFile.close();
                tacFile.close();
                return;
            }

            if (exprResult.empty())
                exprResult = rhs;

            ThreeAddressCode tac;
            tac.op = "=";
            tac.arg1 = exprResult;
            tac.arg2 = "";
            tac.result = lhs;
            tacList.push_back(tac);
            tacFile << lhs << " = " << exprResult << endl;
            cout << lhs << " = " << exprResult << endl;
        }
    }

    codeFile.close();
    tacFile.close();
    // cout << "     Saved to output/threeAddressCode.txt" << endl;
}

void generateAssemblyCode()
{
    ofstream asmFile("output/assemblyCode.asm");
    if (!asmFile.is_open())
    {
        cerr << "Error creating assemblyCode.asm file!" << endl;
        return;
    }

    cout << "  - Generating Assembly Code..." << endl;
    cout << endl;

    map<string, string> tempToReg;
    registerCounter = 0;

    auto resolveOperand = [&](const string &opnd) -> string
    {
        auto it = tempToReg.find(opnd);
        if (it != tempToReg.end())
            return it->second;
        if (isImmediateNumber(opnd))
            return "#" + opnd;
        return opnd;
    };

    for (int i = 0; i < tacList.size(); i++)
    {
        const auto &tac = tacList[i];

        if (tac.op == "=")
        {
            if (tac.arg2.empty())
            {

                if (tempToReg.find(tac.arg1) != tempToReg.end())
                {

                    string line = "MOV " + tempToReg[tac.arg1] + ", " + tac.result;
                    asmFile << line << endl;
                    cout << line << endl;
                    tempToReg.erase(tac.arg1);
                }
                else if (isImmediateNumber(tac.arg1))
                {
                    string line = "MOV #" + tac.arg1 + ", " + tac.result;
                    asmFile << line << endl;
                    cout << line << endl;
                }
                else
                {
                    string line = "MOV " + tac.arg1 + ", " + tac.result;
                    asmFile << line << endl;
                    cout << line << endl;
                }
            }
        }
        else if (tac.op == "u-")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV #0, " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "SUB " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
        else if (tac.op == "+")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "ADD " + resolveOperand(tac.arg2) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
        else if (tac.op == "-")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "SUB " + resolveOperand(tac.arg2) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
        else if (tac.op == "*")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "MUL " + resolveOperand(tac.arg2) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
        else if (tac.op == "/")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "DIV " + resolveOperand(tac.arg2) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
        else if (tac.op == "%")
        {
            string reg = "R" + to_string(registerCounter % 8);

            string line1 = "MOV " + resolveOperand(tac.arg1) + ", " + reg;
            asmFile << line1 << endl;
            cout << line1 << endl;

            string line2 = "MOD " + resolveOperand(tac.arg2) + ", " + reg;
            asmFile << line2 << endl;
            cout << line2 << endl;

            tempToReg[tac.result] = reg;
            registerCounter++;
        }
    }

    asmFile.close();
    cout << endl;
    // cout << "     Saved to output/assemblyCode.asm" << endl;
}

map<char, vector<string>> grammar;
map<char, set<char>> FIRST, FOLLOW;
map<char, map<char, string>> table;
set<char> nonterminals, terminals;

constexpr char EPSILON = '@';
const string EPSILON_STR = "@";

bool isTerminal(char c)
{
    return nonterminals.find(c) == nonterminals.end() && c != EPSILON;
}

set<char> computeFIRST(char X)
{
    if (!FIRST[X].empty())
        return FIRST[X];
    for (string prod : grammar[X])
    {
        if (prod == "ε" || prod == EPSILON_STR)
        {
            FIRST[X].insert(EPSILON);
            continue;
        }
        bool allEps = true;
        for (char symbol : prod)
        {
            if (isTerminal(symbol))
            {
                FIRST[X].insert(symbol);
                allEps = false;
                break;
            }
            set<char> sub = computeFIRST(symbol);
            bool hasEps = false;
            for (char c : sub)
            {
                if (c == EPSILON)
                    hasEps = true;
                else
                    FIRST[X].insert(c);
            }
            if (!hasEps)
            {
                allEps = false;
                break;
            }
        }
        if (allEps)
            FIRST[X].insert(EPSILON);
    }
    return FIRST[X];
}

void computeFOLLOW(char start)
{
    FOLLOW[start].insert('$');
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (auto &r : grammar)
        {
            char A = r.first;
            for (string prod : r.second)
            {
                for (int i = 0; i < prod.size(); i++)
                {
                    char B = prod[i];
                    if (isupper(B))
                    {
                        bool last = (i == prod.size() - 1);
                        if (!last)
                        {
                            char next = prod[i + 1];
                            if (isTerminal(next))
                            {
                                changed |= FOLLOW[B].insert(next).second;
                            }
                            else
                            {
                                for (char c : FIRST[next])
                                    if (c != EPSILON)
                                        changed |= FOLLOW[B].insert(c).second;
                                if (FIRST[next].count(EPSILON))
                                    for (char c : FOLLOW[A])
                                        changed |= FOLLOW[B].insert(c).second;
                            }
                        }
                        else
                        {
                            for (char c : FOLLOW[A])
                                changed |= FOLLOW[B].insert(c).second;
                        }
                    }
                }
            }
        }
    }
}

void buildParsingTable()
{
    for (auto &p : grammar)
    {
        char A = p.first;
        for (string alpha : p.second)
        {
            bool epsAll = true;
            for (int i = 0; i < alpha.size(); i++)
            {
                char X = alpha[i];
                if (isTerminal(X))
                {
                    table[A][X] = alpha;
                    epsAll = false;
                    break;
                }
                set<char> f = FIRST[X];
                for (char t : f)
                {
                    if (t != EPSILON)
                        table[A][t] = alpha;
                }
                if (!f.count(EPSILON))
                {
                    epsAll = false;
                    break;
                }
            }
            if (epsAll || alpha == "ε" || alpha == EPSILON_STR)
            {
                for (char b : FOLLOW[A])
                {
                    table[A][b] = EPSILON_STR;
                }
            }
        }
    }
}

static char g_ll1StartSymbol = '\0';

static string normalizeLl1Input(string s)
{

    s.erase(remove_if(s.begin(), s.end(), [](unsigned char c)
                      { return isspace(c) != 0; }),
            s.end());

    for (size_t pos = 0; (pos = s.find("id", pos)) != string::npos;)
    {
        s.replace(pos, 2, "i");
        pos += 1;
    }
    for (size_t pos = 0; (pos = s.find("num", pos)) != string::npos;)
    {
        s.replace(pos, 3, "n");
        pos += 1;
    }

    return s;
}

static bool buildAndSaveParsingTableFromTransformedGrammar(const string &grammarPath,
                                                           const string &outputPath)
{
    ifstream grammarFile(grammarPath);
    if (!grammarFile.is_open())
    {
        cerr << "Error opening " << grammarPath << " file!" << endl;
        return false;
    }

    // Reset LL(1) state
    grammar.clear();
    FIRST.clear();
    FOLLOW.clear();
    table.clear();
    nonterminals.clear();

    string line;
    char start = '\0';

    while (getline(grammarFile, line))
    {
        if (line.empty())
            continue;

        size_t arrowPos = line.find("->");
        if (arrowPos == string::npos)
            continue;

        string A = line.substr(0, arrowPos);
        string rhs = line.substr(arrowPos + 2);

        A.erase(0, A.find_first_not_of(" \t"));
        A.erase(A.find_last_not_of(" \t") + 1);
        if (A.empty())
            continue;

        char nt = A[0];
        nonterminals.insert(nt);
        if (start == '\0')
            start = nt;

        stringstream ss(rhs);
        string alternative;
        while (getline(ss, alternative, '|'))
        {
            alternative.erase(0, alternative.find_first_not_of(" \t"));
            alternative.erase(alternative.find_last_not_of(" \t") + 1);
            if (alternative.empty())
                continue;
            if (alternative == "ε")
                alternative = EPSILON_STR;
            grammar[nt].push_back(alternative);
        }
    }
    grammarFile.close();

    if (grammar.empty() || start == '\0')
    {
        cerr << "No productions found in " << grammarPath << "!" << endl;
        return false;
    }

    for (char A : nonterminals)
        computeFIRST(A);
    computeFOLLOW(start);
    buildParsingTable();

    g_ll1StartSymbol = start;

    ofstream parsingTableFile(outputPath);
    if (!parsingTableFile.is_open())
    {
        cerr << "Error creating " << outputPath << " file!" << endl;
        return false;
    }

    parsingTableFile << "LL(1) Parsing Table:\n";
    for (char A : nonterminals)
    {
        for (auto &col : table[A])
        {
            const string entry = string("M[") + A + "," + col.first + "] = " + A + "->" + col.second;
            parsingTableFile << entry << "\n";
        }
    }

    parsingTableFile.close();
    return true;
}

bool parseString(string input, char start, bool showTrace = false)
{
    const string originalInput = input;
    input += "$";
    stack<char> st;
    st.push('$');
    st.push(start);
    int i = 0;

    auto printErrorContext = [&](int pos)
    {
        cout << "  Input:  " << originalInput << endl;
        cout << "          ";
        int caretPos = pos;
        if (caretPos < 0)
            caretPos = 0;
        if (caretPos > (int)originalInput.size())
            caretPos = (int)originalInput.size();
        for (int k = 0; k < caretPos; k++)
            cout << ' ';
        cout << "^" << endl;
    };

    if (showTrace)
    {
        cout << "\nParsing Trace:\n";
        cout << string(60, '-') << endl;
        cout << left << setw(20) << "Stack" << setw(15) << "Input" << "Action" << endl;
        cout << string(60, '-') << endl;
    }

    while (!st.empty())
    {
        char X = st.top();
        char a = input[i];

        if (showTrace)
        {
            // Print stack
            stack<char> tempSt = st;
            string stackStr = "";
            while (!tempSt.empty())
            {
                stackStr = tempSt.top() + stackStr;
                tempSt.pop();
            }
            cout << left << setw(20) << stackStr << setw(15) << input.substr(i);
        }

        if (X == a)
        {
            if (showTrace)
                cout << "Match '" << X << "'" << endl;
            st.pop();
            i++;
        }
        else if (isTerminal(X))
        {
            if (showTrace)
                cout << "ERROR: Expected '" << X << "' but found '" << a << "'" << endl;
            cout << "\nParsing Error: Expected '" << X << "' but found '" << a << "' at position " << i << endl;
            printErrorContext(i);
            return false;
        }
        else
        {
            if (table[X][a] == "")
            {
                if (showTrace)
                    cout << "ERROR: No table entry M[" << X << "," << a << "]" << endl;
                cout << "\nParsing Error: No valid production for M[" << X << "," << a << "] at position " << i << endl;
                printErrorContext(i);

                return false;
            }
            string alpha = table[X][a];
            if (showTrace)
                cout << "Apply " << X << " -> " << alpha << endl;
            st.pop();
            if (alpha != "ε" && alpha != EPSILON_STR)
            {
                for (int j = alpha.size() - 1; j >= 0; j--)
                    st.push(alpha[j]);
            }
        }
    }

    if (showTrace)
        cout << string(60, '-') << endl;

    return (i == (int)input.size());
}

int main(int argc, char **argv)
{
    cout << "========================================" << endl;
    cout << "      COMPILER PROJECT      " << endl;
    cout << "========================================" << endl;
    cout << endl;

    commentRemover();
    // cout << "Output saved to commentRemoved/code.c" << endl;
    cout << endl;

    printFileToTerminal("commentRemoved/code.c", "After Comment Removal");
    cout << endl;

    tokenizer();
    cout << endl;

    if (hasCompilationError)
    {
        cout << "========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  Lexical Error Detected" << endl;
        cout << "========================================" << endl;
        return 1;
    }

    leftRecursionRemover();

    if (!buildAndSaveParsingTableFromTransformedGrammar("cfg/afterRemovingLeftRecursion.txt",
                                                        "output/parsingTable.txt"))
    {
        cout << "\n========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  Parser Table Generation Failed" << endl;
        cout << "========================================" << endl;
        return 1;
    }

    if (!semanticAnalysisArithmeticOnly("commentRemoved/code.c"))
    {
        cout << "\n========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  Semantic Error Detected" << endl;
        cout << "========================================" << endl;
        return 1;
    }

    cout << "\nStep-4  Error Checking" << endl;

    string input = "";
    ifstream inputFile("cfg/input.txt");
    if (inputFile.is_open())
    {
        getline(inputFile, input);
        inputFile.close();
        if (!input.empty())
        {
            cout << "  - Input loaded from cfg/input.txt: " << input << endl;
        }
    }

    if (input.empty())
    {
        cout << "  - Generating input from code.c..." << endl;
        input = generateParsingInput();
    }

    if (input.empty())
    {
        cerr << "Failed to get parsing input!" << endl;
        return 1;
    }

    vector<string> expressions;
    stringstream exprStream(input);
    string expr;
    while (getline(exprStream, expr, '|'))
        expressions.push_back(expr);

    bool allCorrect = true;
    if (g_ll1StartSymbol == '\0')
    {
        cerr << "LL(1) start symbol not set; parsing table not built." << endl;
        return 1;
    }

    cout << "  - LL(1) checking ():" << endl;
    for (size_t idx = 0; idx < expressions.size(); idx++)
    {
        string e = expressions[idx];
        trimInPlace(e);
        if (e.empty())
            continue;

        size_t eqPos = e.find('=');
        if (eqPos != string::npos)
            e = e.substr(eqPos + 1);

        e = normalizeLl1Input(e);

        if (e.empty())
        {
            cout << "    [" << (idx + 1) << "] <empty> ... REJECTED" << endl;
            allCorrect = false;
            break;
        }

        bool ok = parseString(e, g_ll1StartSymbol, false);
        cout << "    [" << (idx + 1) << "] " << e << " ... " << (ok ? "ACCEPTED" : "REJECTED") << endl;
        if (!ok)
        {
            allCorrect = false;
            break;
        }
    }

    bool syntaxCorrect = allCorrect;
    cout << endl;

    if (hasCompilationError || !syntaxCorrect)
    {
        cout << "========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        if (hasCompilationError)
            cout << "  Lexical/Semantic Error(s) Detected" << endl;
        if (!syntaxCorrect)
            cout << "  Syntax Error Detected" << endl;
        cout << "========================================" << endl;
        return 1;
    }

    cout << "Step-5 Code Generation" << endl;

    generateThreeAddressCode();

    if (hasCompilationError)
    {
        cout << "\n========================================" << endl;
        cout << "  COMPILATION FAILED!" << endl;
        cout << "  Code Generation Error Detected" << endl;
        cout << "========================================" << endl;
        return 1;
    }

    generateAssemblyCode();

    cout << endl;

    cout << "========================================" << endl;
    cout << "  COMPILATION SUCCESSFUL!" << endl;
    cout << "========================================" << endl;

    return 0;
}
