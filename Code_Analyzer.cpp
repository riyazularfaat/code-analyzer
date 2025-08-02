#include<bits/stdc++.h>

using namespace std;

struct Token
{
    string type;
    string value;
    int lineNo;
};

struct Symbol
{
    string name;
    string type;
    string scope;
    string category;
    int line;
    string description;
};

struct TreeNode
{
    string value;
    vector<TreeNode *> children;
};

vector<string> keywords = {
    "if", "else", "switch", "case", "default", "while", "do", "for", "break", "continue", "return", "goto", "int", "float", "double", "char", "void", "bool", "wchar_t", "short", "long", "signed", "unsigned", "auto", "decltype",
    "static", "extern", "register", "mutable", "thread_local", "const", "volatile", "constexpr", "class", "struct", "union", "enum", "private", "protected", "public", "virtual", "friend", "this", "new", "delete", "explicit",  "typename","static_cast", "dynamic_cast", "const_cast", "reinterpret_cast", "try", "catch", "throw", "noexcept",
    "template", "typename", "using", "operator", "sizeof", "typeid", "alignas", "alignof", "namespace", "asm",  "export", "inline", "true", "false", "nullptr", "static_assert"};

bool isKeyword(const string &str)
{
    return find(keywords.begin(), keywords.end(), str) != keywords.end();
}

bool isIdentifier(const string &str)
{
    return regex_match(str, regex("[a-zA-Z_][a-zA-Z0-9_]*"));
}

bool isNumber(const string &str)
{
    return regex_match(str, regex("[0-9]+"));
}

vector<string> allLines;
vector<Token> allTokens;
vector<Symbol> symbolTable;
string currentScope = "Global";
stack<string> scopeStack;

vector<Token> tokenize(const string &code, int lineNo)
{
    vector<Token> tokens;

    const regex token_patterns(R"((::|<<|>>|==|!=|<=|>=|\+\+|--|\+|\-|\*|/|=|<|>|\(|\)|\{|\}|\[|\]|;|,|#|\"[^\"]*\"|\d+|[a-zA-Z_][a-zA-Z_0-9]*|<|>))");

    auto words_begin = sregex_iterator(code.begin(), code.end(), token_patterns);
    auto words_end = sregex_iterator();

    for (auto it = words_begin; it != words_end; ++it)
    {
        string token = it->str();
        string type;

        if (isKeyword(token))
            type = "KEYWORD";
        else if (isNumber(token))
            type = "NUMBER";
        else if (token == "+" || token == "-" || token == "*" || token == "/" ||
                 token == "=" || token == "==" || token == "!=" || token == "<=" ||
                 token == ">=" || token == "++" || token == "--" || token == "<<" ||
                 token == ">>")
            type = "OPERATOR";
        else if (token == "{" || token == "}" || token == "(" || token == ")" ||
                 token == ";" || token == "," || token == "[" || token == "]" ||
                 token == "#" || token == "::" || token == "<" || token == ">")
            type = "PUNCTUATOR";
        else if (isIdentifier(token))
            type = "IDENTIFIER";
        else
            type = "String literal";

        tokens.push_back({type, token, lineNo});
    }

    return tokens;
}

void generateTokens()
{
    allTokens.clear();
    for (size_t i = 0; i < allLines.size(); ++i)
    {
        auto tokens = tokenize(allLines[i], i + 1);
        allTokens.insert(allTokens.end(), tokens.begin(), tokens.end());
    }

    cout << "\nTokens Generated: " << allTokens.size() << " tokens\n";
    cout << "--------------------------------------------------------------\n";
    cout << left << setw(20) << "Value" << setw(10) << "Line" << setw(15) << "Type" << "\n";
    cout << "--------------------------------------------------------------\n";
    for (const auto &t : allTokens)
        cout << left << setw(20) << t.value << setw(10) << t.lineNo << setw(15) << t.type << "\n";
}

bool isDuplicate(const string &name)
{
    for (const auto &sym : symbolTable)
        if (sym.name == name && sym.scope == currentScope)
            return true;
    return false;
}

void addSymbol(const string &name, const string &type, const string &category, int lineNo, const string &description)
{
    if (!isDuplicate(name))
    {
        symbolTable.push_back({name, type, currentScope, category, lineNo, description});
    }
}

void parseLineForSymbols(string line, int lineNo)
{
    smatch match;
    line = regex_replace(line, regex("//.*"), "");

    regex varRegex(R"((int|float|double|char|bool)\s+([a-zA-Z_]\w*)\s*(=.*)?;)");
    while (regex_search(line, match, varRegex))
    {
        string name = match[2];
        string type = match[1];
        string desc = "Assigned value";
        if (match[3].matched)
        {
            desc += match[3].str();
        }
        addSymbol(name, type, "Local Var", lineNo, desc);
        line = match.suffix();
    }

    regex funcRegex(R"((int|float|double|char|bool|void)\s+([a-zA-Z_]\w*)\s*\(([^)]*)\)\s*\{?)");
    if (regex_search(line, match, funcRegex))
    {
        string returnType = match[1];
        string funcName = match[2];
        string params = match[3];

        string cleanedParams = regex_replace(params, regex(R"(\b[a-zA-Z_]\w*\b(?=(,|\s|$)))"), "");
        cleanedParams = regex_replace(cleanedParams, regex(R"(,\s*)"), ", ");
        cleanedParams = regex_replace(cleanedParams, regex(R"(^\s+|\s+$)"), "");

        string fullType = returnType + "(" + cleanedParams + ")";
        string desc = (funcName == "main") ? "Entry point of the program" : "Function to add two integers";

        currentScope = "Global";
        addSymbol(funcName, fullType, "Function", lineNo, desc);

        currentScope = funcName;

        regex paramRegex(R"((int|float|double|char|bool)\s+([a-zA-Z_]\w*))");
        auto begin = sregex_iterator(params.begin(), params.end(), paramRegex);
        auto end = sregex_iterator();
        for (auto it = begin; it != end; ++it)
        {
            string type = (*it)[1];
            string name = (*it)[2];
            string desc = "Parameter to `" + funcName + "` function";
            addSymbol(name, type, "Parameter", lineNo, desc);
        }
    }

    if (line.find("}") != string::npos && currentScope != "Global")
    {
        currentScope = "Global";
    }
}

void generateSymbolTable()
{
    symbolTable.clear();
    currentScope = "Global";
    while (!scopeStack.empty())
        scopeStack.pop();

    symbolTable.push_back({"std", "namespace", "Global", "Namespace", 1, "Standard C++ library namespace"});
    symbolTable.push_back({"cout", "ostream", "std", "Object", 1, "Standard output stream object"});
    symbolTable.push_back({"cin", "istream", "std", "Object", 1, "Standard input stream object"});
    symbolTable.push_back({"endl", "manipulator", "std", "Manipulator", 1, "End line manipulator"});

    for (size_t i = 0; i < allLines.size(); ++i)
    {
        parseLineForSymbols(allLines[i], i + 1);
    }

    cout << "\nSymbol Table:\n";
    cout << "+" << string(10, '-') << "+" << string(18, '-') << "+" << string(12, '-') << "+"
         << string(12, '-') << "+" << string(6, '-') << "+" << string(40, '-') << "+\n";
    cout << "| " << left << setw(8) << "Name" << " | " << setw(16) << "Type" << " | "
         << setw(10) << "Scope" << " | " << setw(10) << "Category" << " | "
         << setw(4) << "Line" << " | " << setw(38) << "Description" << " |\n";
    cout << "+" << string(10, '-') << "+" << string(18, '-') << "+" << string(12, '-') << "+"
         << string(12, '-') << "+" << string(6, '-') << "+" << string(40, '-') << "+\n";

    for (const auto &sym : symbolTable)
    {
        cout << "| " << left << setw(8) << sym.name.substr(0, 8) << " | "
             << setw(16) << sym.type.substr(0, 16) << " | "
             << setw(10) << sym.scope.substr(0, 10) << " | "
             << setw(10) << sym.category.substr(0, 10) << " | "
             << setw(4) << sym.line << " | "
             << setw(38) << sym.description.substr(0, 38) << " |\n";
    }
    cout << "+" << string(10, '-') << "+" << string(18, '-') << "+" << string(12, '-') << "+"
         << string(12, '-') << "+" << string(6, '-') << "+" << string(40, '-') << "+\n";
}

TreeNode *newNode(const string &val)
{
    return new TreeNode{val, {}};
}

TreeNode *buildSimpleSyntaxTree()
{
    TreeNode *root = newNode("TranslationUnit");

    for (const string &line : allLines)
    {
        string trimmed = regex_replace(line, regex("^\\s+|\\s+$"), "");

        if (trimmed.find("#include") == 0)
        {
            TreeNode *include = newNode("IncludeDirective");
            smatch match;
            if (regex_search(trimmed, match, regex(R"#(<[^>]+>)#")))
                include->children.push_back(newNode(match.str()));
            root->children.push_back(include);
        }

        else if (regex_match(trimmed, regex(R"((int|void|float|char)\s+\w+\s*\(.*\)\s*\{?)")))
        {
            smatch match;
            regex_search(trimmed, match, regex(R"((int|void|float|char))"));
            string returnType = match.str();
            regex_search(trimmed, match, regex(R"(\w+(?=\())"));
            string funcName = match.str();
            regex_search(trimmed, match, regex(R"(\(.*\))"));
            string params = match.str();

            TreeNode *func = newNode("FunctionDefinition: " + funcName);
            func->children.push_back(newNode("ReturnType: " + returnType));
            func->children.push_back(newNode("FunctionName: " + funcName));

            TreeNode *paramNode = newNode("Parameters");
            smatch pMatch;
            string paramCopy = params;
            while (regex_search(paramCopy, pMatch, regex(R"((int|float|char)\s+\w+)")))
            {
                paramNode->children.push_back(newNode("Parameter: " + pMatch.str()));
                paramCopy = pMatch.suffix();
            }
            if (paramNode->children.empty())
                paramNode->children.push_back(newNode("(none)"));

            func->children.push_back(paramNode);
            func->children.push_back(newNode("Body")); 
            root->children.push_back(func);
        }

        else if (regex_match(trimmed, regex(R"(int\s+\w+\s*=\s*[^;]+;)")))
        {
            smatch match;
            regex_search(trimmed, match, regex(R"(int)"));
            string type = match.str();
            regex_search(trimmed, match, regex(R"(\b\w+\b(?=\s*=))"));
            string name = match.str();
            regex_search(trimmed, match, regex(R"(=\s*(.+);)"));
            string initializer = match[1];

            TreeNode *decl = newNode("VariableDeclaration");
            decl->children.push_back(newNode("Type: " + type));
            decl->children.push_back(newNode("Name: " + name));

            if (regex_match(initializer, regex(R"(\d+)")))
                decl->children.push_back(newNode("Initializer: Literal " + initializer));
            else if (regex_match(initializer, regex(R"(\w+\s*\+\s*\w+)")))
            {
                TreeNode *expr = newNode("Initializer: BinaryExpression");
                smatch parts;
                regex_search(initializer, parts, regex(R"((\w+)\s*\+\s*(\w+))"));
                expr->children.push_back(newNode("Left: Identifier " + parts[1].str()));
                expr->children.push_back(newNode("Operator: +"));
                expr->children.push_back(newNode("Right: Identifier " + parts[2].str()));
                decl->children.push_back(expr);
            }
            else if (regex_match(initializer, regex(R"(\w+\s*\(.*\))")))
            {
                TreeNode *call = newNode("Initializer: FunctionCall");
                regex_search(initializer, match, regex(R"(\w+(?=\())"));
                call->children.push_back(newNode("FunctionName: " + match.str()));

                TreeNode *args = newNode("Arguments");
                regex_search(initializer, match, regex(R"(\((.*)\))"));
                string argStr = match[1];
                stringstream ss(argStr);
                string arg;
                while (getline(ss, arg, ','))
                {
                    args->children.push_back(newNode("Identifier: " + regex_replace(arg, regex("^\\s+|\\s+$"), "")));
                }
                call->children.push_back(args);
                decl->children.push_back(call);
            }

            if (!root->children.empty() && root->children.back()->value.find("FunctionDefinition") == 0)
            {
                TreeNode *func = root->children.back();
                TreeNode *body = func->children.back();
                body->children.push_back(decl);
            }
        }

        else if (trimmed.find("return ") == 0)
        {
            smatch match;
            regex_search(trimmed, match, regex(R"(return\s+(.+);)"));
            TreeNode *ret = newNode("ReturnStatement");
            ret->children.push_back(newNode("Identifier: " + match[1].str()));

            if (!root->children.empty() && root->children.back()->value.find("FunctionDefinition") == 0)
            {
                TreeNode *func = root->children.back();
                TreeNode *body = func->children.back();
                body->children.push_back(ret);
            }
        }

        else if (trimmed.find("std::cout") != string::npos)
        {
            TreeNode *expr = newNode("ExpressionStatement");
            expr->children.push_back(newNode("FunctionCall: std::cout << total"));
            if (!root->children.empty() && root->children.back()->value.find("FunctionDefinition") == 0)
            {
                TreeNode *func = root->children.back();
                TreeNode *body = func->children.back();
                body->children.push_back(expr);
            }
        }
    }

    return root;
}

void printSyntaxTree(TreeNode *root, int depth = 0)
{
    for (int i = 0; i < depth; ++i)
        cout << "    ";
    cout << root->value << "\n";
    for (auto *child : root->children)
        printSyntaxTree(child, depth + 1);
}

void generateSyntaxTree()
{
    TreeNode *syntaxTree = buildSimpleSyntaxTree();
    cout << "\nSyntax Tree:\n";
    printSyntaxTree(syntaxTree);
}

void showMenu()
{
    cout << "\n\n===== Code Analyzer Menu =====\n";
    cout << "1. Generate Tokens\n";
    cout << "2. Generate Symbol Table\n";
    cout << "3. Generate Syntax Tree\n";
    cout << "4. Run All\n";
    cout << "5. Exit\n";
    cout << "Select an option: ";
}

int main()
{
    string filename;
    cout << "Enter the filename of the C/C++ source code: ";
    cin >> filename;

    ifstream file(filename);
    if (!file.is_open())
    {
        cerr << "Failed to open the file.\n";
        return 1;
    }

    string line;
    while (getline(file, line))
        allLines.push_back(line);
    file.close();

    int choice;
    do
    {
        showMenu();
        cin >> choice;

        switch (choice)
        {
        case 1:
            generateTokens();
            break;
        case 2:
            generateSymbolTable();
            break;
        case 3:
            generateSyntaxTree();
            break;
        case 4:
            generateTokens();
            generateSymbolTable();
            generateSyntaxTree();
            break;
        case 5:
            cout << "Exiting...\n";
            break;
        default:
            cout << "Invalid option. Try again.\n";
        }
    } while (choice != 5);

    return 0;
}
