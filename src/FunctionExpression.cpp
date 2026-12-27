#include "FunctionExpression.h"

#include <cerrno>
#include <cmath>
#include <cwctype>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace FunctionExpression
{
namespace
{
enum class TokenKind
{
    End, Number, Identifier, Plus, Minus, Star, Slash, Caret,
    LeftParenthesis, RightParenthesis, LeftBracket, RightBracket,
    LeftBrace, RightBrace, Comma, Invalid
};

struct Token
{
    TokenKind kind = TokenKind::End;
    std::size_t position = 0;
    std::wstring text;
    double number = 0.0;
    ParseError error = ParseError::None;
};

std::wstring Lower(std::wstring_view text)
{
    std::wstring result(text);
    for (wchar_t& character : result)
        character = static_cast<wchar_t>(std::towlower(character));
    return result;
}

class Tokenizer
{
public:
    explicit Tokenizer(std::wstring_view source) : source_(source) {}

    Token Next()
    {
        while (position_ < source_.size() && std::iswspace(source_[position_]))
            ++position_;
        if (position_ == source_.size()) return {TokenKind::End, position_};

        const std::size_t start = position_;
        const wchar_t character = source_[position_++];
        switch (character)
        {
        case L'+': return {TokenKind::Plus, start};
        case L'-': return {TokenKind::Minus, start};
        case L'*': return {TokenKind::Star, start};
        case L'/': return {TokenKind::Slash, start};
        case L'^': return {TokenKind::Caret, start};
        case L'(': return {TokenKind::LeftParenthesis, start};
        case L')': return {TokenKind::RightParenthesis, start};
        case L'[': return {TokenKind::LeftBracket, start};
        case L']': return {TokenKind::RightBracket, start};
        case L'{': return {TokenKind::LeftBrace, start};
        case L'}': return {TokenKind::RightBrace, start};
        case L',': return {TokenKind::Comma, start};
        default: break;
        }

        if (std::iswdigit(character) || character == L'.')
        {
            bool integerDigits = std::iswdigit(character) != 0;
            while (position_ < source_.size() && std::iswdigit(source_[position_]))
            {
                integerDigits = true;
                ++position_;
            }
            bool fractionalDigits = false;
            if (character != L'.' && position_ < source_.size() && source_[position_] == L'.')
            {
                ++position_;
                while (position_ < source_.size() && std::iswdigit(source_[position_]))
                {
                    fractionalDigits = true;
                    ++position_;
                }
            }
            else if (character == L'.')
            {
                while (position_ < source_.size() && std::iswdigit(source_[position_]))
                {
                    fractionalDigits = true;
                    ++position_;
                }
            }
            if (!integerDigits && !fractionalDigits)
                return {TokenKind::Invalid, start, {}, 0.0, ParseError::InvalidNumber};

            if (position_ < source_.size() &&
                (source_[position_] == L'e' || source_[position_] == L'E'))
            {
                ++position_;
                if (position_ < source_.size() &&
                    (source_[position_] == L'+' || source_[position_] == L'-')) ++position_;
                const std::size_t exponentStart = position_;
                while (position_ < source_.size() && std::iswdigit(source_[position_])) ++position_;
                if (position_ == exponentStart)
                    return {TokenKind::Invalid, start, {}, 0.0, ParseError::InvalidNumber};
            }

            std::wstring text(source_.substr(start, position_ - start));
            wchar_t* end = nullptr;
            errno = 0;
            const double value = std::wcstod(text.c_str(), &end);
            if (end != text.c_str() + text.size() || errno == ERANGE || !std::isfinite(value))
                return {TokenKind::Invalid, start, std::move(text), 0.0, ParseError::InvalidNumber};
            return {TokenKind::Number, start, std::move(text), value};
        }

        if (std::iswalpha(character) || character == L'_' || character == L'π')
        {
            while (position_ < source_.size() &&
                (std::iswalnum(source_[position_]) || source_[position_] == L'_')) ++position_;
            return {TokenKind::Identifier, start,
                std::wstring(source_.substr(start, position_ - start))};
        }
        return {TokenKind::Invalid, start, std::wstring(1, character), 0.0,
            ParseError::UnexpectedToken};
    }

private:
    std::wstring_view source_;
    std::size_t position_ = 0;
};

std::unique_ptr<AstNode> Constant(double value)
{
    auto node = std::make_unique<AstNode>();
    node->kind = AstNode::Kind::Constant;
    node->constant = value;
    return node;
}

class Parser
{
public:
    explicit Parser(std::wstring_view source) : tokenizer_(source) { Advance(); }
    std::vector<std::pair<std::wstring,double>> bindings;

    ParseExpressionResult Parse()
    {
        if (current_.kind == TokenKind::End)
            return Failure(ParseError::UnexpectedEnd, current_.position);
        auto root = ParseAddition(0);
        if (error_ != ParseError::None) return Failure(error_, errorPosition_);
        if (IsClosing(current_.kind))
            return Failure(ParseError::UnexpectedClosingParenthesis, current_.position);
        if (current_.kind != TokenKind::End)
            return Failure(current_.error == ParseError::None ? ParseError::UnexpectedToken : current_.error,
                current_.position);
        ParseExpressionResult result;
        result.valid = true;
        result.ast.root = std::move(root);
        return result;
    }

private:
    bool CheckDepth(std::size_t depth)
    {
        if (depth <= kMaximumParseDepth) return true;
        SetError(ParseError::RecursionLimit, current_.position);
        return false;
    }

    std::unique_ptr<AstNode> ParseAddition(std::size_t depth)
    {
        if (!CheckDepth(depth)) return {};
        auto left = ParseMultiplication(depth);
        while (error_ == ParseError::None &&
            (current_.kind == TokenKind::Plus || current_.kind == TokenKind::Minus))
        {
            const auto operation = current_.kind == TokenKind::Plus
                ? BinaryOperator::Add : BinaryOperator::Subtract;
            Advance();
            auto right = ParseMultiplication(depth);
            left = Binary(operation, std::move(left), std::move(right));
        }
        return left;
    }

    std::unique_ptr<AstNode> ParseMultiplication(std::size_t depth)
    {
        if (!CheckDepth(depth)) return {};
        auto left = ParseUnary(depth);
        while (error_ == ParseError::None)
        {
            const bool explicitMultiply = current_.kind == TokenKind::Star;
            const bool explicitDivide = current_.kind == TokenKind::Slash;
            const bool implicitMultiply = current_.kind == TokenKind::Identifier ||
                IsOpening(current_.kind);
            if (!explicitMultiply && !explicitDivide && !implicitMultiply)
                break;
            const auto operation = explicitDivide ? BinaryOperator::Divide :
                BinaryOperator::Multiply;
            if (!implicitMultiply) Advance();
            auto right = ParseUnary(depth);
            left = Binary(operation, std::move(left), std::move(right));
        }
        return left;
    }

    std::unique_ptr<AstNode> ParseUnary(std::size_t depth)
    {
        if (!CheckDepth(depth)) return {};
        if (current_.kind == TokenKind::Plus || current_.kind == TokenKind::Minus)
        {
            const auto operation = current_.kind == TokenKind::Plus
                ? UnaryOperator::Plus : UnaryOperator::Minus;
            Advance();
            auto node = std::make_unique<AstNode>();
            node->kind = AstNode::Kind::Unary;
            node->unary = operation;
            node->left = ParseUnary(depth + 1);
            return node;
        }
        return ParsePower(depth);
    }

    std::unique_ptr<AstNode> ParsePower(std::size_t depth)
    {
        if (!CheckDepth(depth)) return {};
        auto left = ParsePrimary(depth);
        if (error_ == ParseError::None && current_.kind == TokenKind::Caret)
        {
            Advance();
            // Unary on the RHS permits 2^-3 while recursive Power keeps ^ right associative.
            left = Binary(BinaryOperator::Power, std::move(left), ParseUnary(depth + 1));
        }
        return left;
    }

    std::unique_ptr<AstNode> ParsePrimary(std::size_t depth)
    {
        if (!CheckDepth(depth)) return {};
        if (current_.kind == TokenKind::Invalid)
        {
            SetError(current_.error, current_.position);
            return {};
        }
        if (current_.kind == TokenKind::End)
        {
            SetError(ParseError::UnexpectedEnd, current_.position);
            return {};
        }
        if (IsClosing(current_.kind))
        {
            SetError(ParseError::UnexpectedClosingParenthesis, current_.position);
            return {};
        }
        if (current_.kind == TokenKind::Number)
        {
            const double value = current_.number;
            Advance();
            return Constant(value);
        }
        if (IsOpening(current_.kind))
        {
            const TokenKind opening = current_.kind;
            const TokenKind expectedClosing = ClosingFor(opening);
            Advance();
            auto expression = ParseAddition(depth + 1);
            if (error_ != ParseError::None) return expression;
            if (current_.kind != expectedClosing)
            {
                SetError(IsClosing(current_.kind) ? ParseError::MismatchedDelimiter :
                    opening == TokenKind::LeftParenthesis ?
                        ParseError::MissingClosingParenthesis :
                        ParseError::MissingClosingDelimiter,
                    current_.position);
                return expression;
            }
            Advance();
            return expression;
        }
        if (current_.kind == TokenKind::Identifier)
            return ParseIdentifier(depth + 1);

        SetError(ParseError::UnexpectedToken, current_.position);
        return {};
    }

    std::unique_ptr<AstNode> ParseIdentifier(std::size_t depth)
    {
        const std::size_t position = current_.position;
        const std::wstring name = Lower(current_.text);
        Advance();
        if (current_.kind != TokenKind::LeftParenthesis)
        {
            std::optional<VariableIdentifier> variable;
            for(const auto& [key,v]:bindings)if(name==key)return Constant(v);
            if (name == L"x") variable = VariableIdentifier::X;
            else if (name == L"y") variable = VariableIdentifier::Y;
            else if (name == L"z") variable = VariableIdentifier::Z;
            else if (name == L"t") variable = VariableIdentifier::T;
            if (variable)
            {
                auto node = std::make_unique<AstNode>();
                node->kind = AstNode::Kind::Variable;
                node->variable = *variable;
                return node;
            }
            if (name == L"pi" || name == L"π") return Constant(std::acos(-1.0));
            if (name == L"e") return Constant(std::exp(1.0));
            SetError(ParseError::UnknownIdentifier, position);
            return {};
        }

        const auto function = FindFunction(name);
        if (!function && name != L"pow")
        {
            SetError(ParseError::UnknownFunction, position);
            return {};
        }
        Advance();
        std::vector<std::unique_ptr<AstNode>> arguments;
        if (current_.kind != TokenKind::RightParenthesis)
        {
            arguments.push_back(ParseAddition(depth + 1));
            while (error_ == ParseError::None && current_.kind == TokenKind::Comma)
            {
                Advance();
                arguments.push_back(ParseAddition(depth + 1));
            }
        }
        if (error_ != ParseError::None) return {};
        if (current_.kind != TokenKind::RightParenthesis)
        {
            SetError(ParseError::MissingClosingParenthesis, current_.position);
            return {};
        }
        Advance();
        if (arguments.size() != (name == L"pow" || TwoInputs(*function) || *function == FunctionKind::Minimum || *function == FunctionKind::Maximum || *function == FunctionKind::Atan2 ? 2u : 1u))
        {
            SetError(ParseError::InvalidArity, position);
            return {};
        }
        if(name==L"pow")return Binary(BinaryOperator::Power,std::move(arguments[0]),std::move(arguments[1]));
        auto node = std::make_unique<AstNode>();
        node->kind = AstNode::Kind::FunctionCall;
        node->function = *function;
        node->left = std::move(arguments.front());
        if (arguments.size() == 2) node->right = std::move(arguments.back());
        return node;
    }

    static bool TwoInputs(FunctionKind f){
        using F=FunctionKind;
        return f==F::Perm||f==F::Comb||f==F::Beta||f==F::LogBeta||f==F::BesselJ||f==F::BesselY;
    }
    static std::optional<FunctionKind> FindFunction(const std::wstring& name)
    {
        for(unsigned i=0;i<std::size(SpecialNames);++i)
            if(name==SpecialNames[i])return FunctionKind(unsigned(FunctionKind::Factorial)+i);
        if (name == L"log1p") return FunctionKind::Log1p;
        if (name == L"expm1") return FunctionKind::Expm1;
        if (name == L"cbrt") return FunctionKind::Cbrt;
        if (name == L"log2") return FunctionKind::Log2;
        if (name == L"min") return FunctionKind::Minimum;
        if (name == L"max") return FunctionKind::Maximum;
        if (name == L"sin") return FunctionKind::Sin;
        if (name == L"cos") return FunctionKind::Cos;
        if (name == L"tan") return FunctionKind::Tan;
        if (name == L"asin" || name == L"arcsin") return FunctionKind::Asin;
        if (name == L"acos" || name == L"arccos") return FunctionKind::Acos;
        if (name == L"atan" || name == L"arctan") return FunctionKind::Atan;
        if (name == L"atan2") return FunctionKind::Atan2;
        if (name == L"sinh") return FunctionKind::Sinh;
        if (name == L"cosh") return FunctionKind::Cosh;
        if (name == L"tanh") return FunctionKind::Tanh;
        if (name == L"asinh" || name == L"arcsinh") return FunctionKind::Asinh;
        if (name == L"acosh" || name == L"arccosh") return FunctionKind::Acosh;
        if (name == L"atanh" || name == L"arctanh") return FunctionKind::Atanh;
        if (name == L"sqrt") return FunctionKind::Sqrt;
        if (name == L"abs") return FunctionKind::Abs;
        if (name == L"exp") return FunctionKind::Exp;
        if (name == L"ln") return FunctionKind::Ln;
        if (name == L"log" || name == L"log10") return FunctionKind::Log10;
        return std::nullopt;
    }

    static bool IsOpening(TokenKind kind) noexcept
    {
        return kind == TokenKind::LeftParenthesis || kind == TokenKind::LeftBracket ||
            kind == TokenKind::LeftBrace;
    }

    static bool IsClosing(TokenKind kind) noexcept
    {
        return kind == TokenKind::RightParenthesis || kind == TokenKind::RightBracket ||
            kind == TokenKind::RightBrace;
    }

    static TokenKind ClosingFor(TokenKind opening) noexcept
    {
        if (opening == TokenKind::LeftBracket) return TokenKind::RightBracket;
        if (opening == TokenKind::LeftBrace) return TokenKind::RightBrace;
        return TokenKind::RightParenthesis;
    }

    static std::unique_ptr<AstNode> Binary(BinaryOperator operation,
        std::unique_ptr<AstNode> left, std::unique_ptr<AstNode> right)
    {
        auto node = std::make_unique<AstNode>();
        node->kind = AstNode::Kind::Binary;
        node->binary = operation;
        node->left = std::move(left);
        node->right = std::move(right);
        return node;
    }

    void Advance() { current_ = tokenizer_.Next(); }
    void SetError(ParseError error, std::size_t position)
    {
        if (error_ == ParseError::None)
        {
            error_ = error;
            errorPosition_ = position;
        }
    }
    static ParseExpressionResult Failure(ParseError error, std::size_t position)
    {
        ParseExpressionResult result;
        result.error = error;
        result.errorPosition = position;
        return result;
    }

    Tokenizer tokenizer_;
    Token current_;
    ParseError error_ = ParseError::None;
    std::size_t errorPosition_ = 0;
};

EvaluationResult Failure(EvaluationError error) noexcept
{
    return {false, 0.0, error};
}

EvaluationResult Checked(double value, bool overflow = false) noexcept
{
    if (std::isnan(value)) return Failure(EvaluationError::DomainError);
    if (!std::isfinite(value))
        return Failure(overflow ? EvaluationError::Overflow : EvaluationError::NonFiniteResult);
    return {true, value, EvaluationError::None};
}

EvaluationResult EvaluateNode(const AstNode& node,
    const VariableBindings& variables) noexcept
{
    switch (node.kind)
    {
    case AstNode::Kind::Constant: return Checked(node.constant);
    case AstNode::Kind::Variable:
    {
        const auto value = variables.Get(node.variable);
        if (!value) return Failure(EvaluationError::MissingVariable);
        return std::isfinite(*value) ? Checked(*value) :
            Failure(EvaluationError::NonFiniteResult);
    }
    case AstNode::Kind::Unary:
    {
        if (!node.left) return Failure(EvaluationError::NonFiniteResult);
        auto operand = EvaluateNode(*node.left, variables);
        if (!operand.valid) return operand;
        return Checked(node.unary == UnaryOperator::Minus ? -operand.value : operand.value);
    }
    case AstNode::Kind::Binary:
    {
        if (!node.left || !node.right) return Failure(EvaluationError::NonFiniteResult);
        auto left = EvaluateNode(*node.left, variables);
        if (!left.valid) return left;
        auto right = EvaluateNode(*node.right, variables);
        if (!right.valid) return right;
        switch (node.binary)
        {
        case BinaryOperator::Add: return Checked(left.value + right.value, true);
        case BinaryOperator::Subtract: return Checked(left.value - right.value, true);
        case BinaryOperator::Multiply: return Checked(left.value * right.value, true);
        case BinaryOperator::Divide:
            if (right.value == 0.0) return Failure(EvaluationError::DivisionByZero);
            return Checked(left.value / right.value, true);
        case BinaryOperator::Power:
            if (left.value == 0.0 && right.value == 0.0)
                return Failure(EvaluationError::DomainError);
            if (left.value == 0.0 && right.value < 0.0)
                return Failure(EvaluationError::DivisionByZero);
            if (left.value < 0.0 && std::trunc(right.value) != right.value)
                return Failure(EvaluationError::DomainError);
            errno = 0;
            {
                const double result = std::pow(left.value, right.value);
                if (std::isnan(result)) return Failure(EvaluationError::DomainError);
                return Checked(result, errno == ERANGE || std::isinf(result));
            }
        }
        break;
    }
    case AstNode::Kind::FunctionCall:
    {
        if (!node.left) return Failure(EvaluationError::NonFiniteResult);
        auto argument = EvaluateNode(*node.left, variables);
        if (!argument.valid) return argument;
        const double value = argument.value;
        if(SpecialName(node.function)){
            using F=FunctionKind;
            auto f=node.function;
            double x=value,y=0;
            if(node.right){
                auto b=EvaluateNode(*node.right,variables);
                if(!b.valid)return b;
                y=b.value;
            }
            auto bad=[](){return Failure(EvaluationError::DomainError);};
            auto natural=[](double n){return n>=0&&n==std::floor(n)&&n<=9007199254740991.;};
            double result=0;
            errno=0;
            try{
                if(f==F::Factorial||f==F::DoubleFactorial||f==F::LogFactorial){
                    if(!natural(x))return bad();
                    if(f==F::LogFactorial)return Checked(std::lgamma(x+1),true);
                    if(x>300)return Failure(EvaluationError::Overflow);
                    result=1;
                    for(int i=int(x);i>1;i-=f==F::Factorial?1:2)result*=i;
                }else if(f==F::Comb||f==F::Perm){
                    if(!natural(x)||!natural(y)||y>x)return bad();
                    if(f==F::Comb)y=std::min(y,x-y);
                    if(y>1024)return Failure(EvaluationError::Overflow);
                    result=1;
                    for(int i=1;i<=int(y);++i)result*=(x-y+i)/(f==F::Comb?i:1);
                    if(result<1e12)result=std::round(result);
                }else if(f==F::Gamma||f==F::LogGamma){
                    if(x<=0&&x==std::floor(x))return bad();
                    if(f==F::LogGamma)return Checked(std::lgamma(x),true);
                    result=std::tgamma(x);
                }else if(f==F::Beta||f==F::LogBeta){
                    if(!(x>0&&y>0)||x>10000||y>10000)return bad();
                    double logB=std::lgamma(x)+std::lgamma(y)-std::lgamma(x+y);
                    if(f==F::LogBeta)return Checked(logB,true);
                    result=std::exp(logB);
                }else if(f==F::Erf)return Checked(std::erf(x));
                else if(f==F::Erfc)result=std::erfc(x);
                else{
                    if(!natural(x)||x>32||y<0||y>1000||(f==F::BesselY&&y==0))return bad();
                    if(y==0)return Checked(x==0?1.:0.);
                    result=f==F::BesselJ?std::cyl_bessel_j(x,y):std::cyl_neumann(x,y);
                }
            }catch(...){return bad();}
            if(result==0||std::fpclassify(result)==FP_SUBNORMAL)return Failure(EvaluationError::Underflow);
            return Checked(result,true);
        }
        switch (node.function)
        {
        case FunctionKind::Sin: return Checked(std::sin(value));
        case FunctionKind::Cos: return Checked(std::cos(value));
        case FunctionKind::Tan: return Checked(std::tan(value));
        case FunctionKind::Asin:
            if (value < -1.0 || value > 1.0) return Failure(EvaluationError::DomainError);
            return Checked(std::asin(value));
        case FunctionKind::Acos:
            if (value < -1.0 || value > 1.0) return Failure(EvaluationError::DomainError);
            return Checked(std::acos(value));
        case FunctionKind::Atan: return Checked(std::atan(value));
        case FunctionKind::Minimum:
        case FunctionKind::Maximum:
        case FunctionKind::Atan2:
        {
            if (!node.right) return Failure(EvaluationError::DomainError);
            auto x = EvaluateNode(*node.right, variables);
            if (!x.valid) return x;
            if(node.function==FunctionKind::Minimum)return Checked(std::fmin(value,x.value));
            if(node.function==FunctionKind::Maximum)return Checked(std::fmax(value,x.value));
            if (x.value == 0 && value == 0) return Failure(EvaluationError::DomainError);
            return Checked(std::atan2(value, x.value));
        }
        case FunctionKind::Sinh: return Checked(std::sinh(value));
        case FunctionKind::Cosh: return Checked(std::cosh(value));
        case FunctionKind::Tanh: return Checked(std::tanh(value));
        case FunctionKind::Asinh: return Checked(std::asinh(value));
        case FunctionKind::Acosh:
            if (value < 1) return Failure(EvaluationError::DomainError);
            return Checked(std::acosh(value));
        case FunctionKind::Atanh:
            if (std::abs(value) >= 1) return Failure(EvaluationError::DomainError);
            return Checked(std::atanh(value));
        case FunctionKind::Sqrt:
            if (value < 0.0) return Failure(EvaluationError::DomainError);
            return Checked(std::sqrt(value));
        case FunctionKind::Abs: return Checked(std::abs(value));
        case FunctionKind::Exp:
            errno = 0;
            {
                const double result = std::exp(value);
                return Checked(result, errno == ERANGE || std::isinf(result));
            }
        case FunctionKind::Ln:
            if (value <= 0.0) return Failure(EvaluationError::DomainError);
            return Checked(std::log(value));
        case FunctionKind::Cbrt: return Checked(std::cbrt(value));
        case FunctionKind::Expm1: return Checked(std::expm1(value),true);
        case FunctionKind::Log1p:
            if(value<=-1)return Failure(EvaluationError::DomainError);
            return Checked(std::log1p(value));
        case FunctionKind::Log2:
            if(value<=0)return Failure(EvaluationError::DomainError);
            return Checked(std::log2(value));
        case FunctionKind::Log10:
            if (value <= 0.0) return Failure(EvaluationError::DomainError);
            return Checked(std::log10(value));
        }
        break;
    }
    }
    return Failure(EvaluationError::NonFiniteResult);
}

void CollectNodeVariables(const AstNode* node,
    std::array<bool, 4>& found) noexcept
{
    if (!node) return;
    if (node->kind == AstNode::Kind::Variable)
        found[static_cast<std::size_t>(node->variable)] = true;
    CollectNodeVariables(node->left.get(), found);
    CollectNodeVariables(node->right.get(), found);
}
}

ParseExpressionResult ParseBoundExpression(std::wstring_view source,bool allowTime)
{
    auto sep=source.find(L';');
    Parser parser(source.substr(0,sep));
    auto bad=[](){return Parser(L"?").Parse();};
    while(sep!=source.npos){
        source.remove_prefix(sep+1);
        sep=source.find(L';');
        auto part=source.substr(0,sep);
        auto eq=part.find(L'=');
        if(eq==part.npos||parser.bindings.size()>=16)return bad();
        auto key=Lower(std::wstring(part.substr(0,eq)));
        if(key.empty()||key.size()>24||key.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789_")!=key.npos||
           key.front()<L'a'||key.front()>L'z'||key==L"x"||key==L"y"||key==L"z"||(!allowTime&&key==L"t")||key==L"e"||key==L"pi")return bad();
        for(auto& b:parser.bindings)if(b.first==key)return bad();
        auto rhs=Parser(part.substr(eq+1)).Parse();
        if(!rhs.valid||!CollectVariables(rhs.ast).empty())return bad();
        auto v=EvaluateExpression(rhs.ast,VariableBindings{});
        if(!v.valid||!std::isfinite(v.value))return bad();
        parser.bindings.emplace_back(key,v.value);
    }
    return parser.Parse();
}

ParseExpressionResult ParseExpression(std::wstring_view expression)
{
    return Parser(expression).Parse();
}

EvaluationResult EvaluateExpression(const ExpressionAst& ast, double x) noexcept
{
    VariableBindings variables;
    variables.Set(VariableIdentifier::X, x);
    return EvaluateExpression(ast, variables);
}

EvaluationResult EvaluateExpression(const ExpressionAst& ast,
    const VariableBindings& variables) noexcept
{
    if (!ast.root) return Failure(EvaluationError::NonFiniteResult);
    return EvaluateNode(*ast.root, variables);
}

std::vector<VariableIdentifier> CollectVariables(const ExpressionAst& ast)
{
    std::array<bool, 4> found{};
    CollectNodeVariables(ast.root.get(), found);
    std::vector<VariableIdentifier> result;
    for (std::size_t index = 0; index < found.size(); ++index)
        if (found[index])
            result.push_back(static_cast<VariableIdentifier>(index));
    return result;
}
}
