#pragma once

#include <cstddef>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace FunctionExpression
{
enum class UnaryOperator { Plus, Minus };
enum class BinaryOperator { Add, Subtract, Multiply, Divide, Power };
enum class VariableIdentifier { X = 0, Y = 1, Z = 2, T = 3 };
enum class FunctionKind
{
    Sin, Cos, Tan, Asin, Acos, Atan, Sqrt, Abs, Exp, Ln, Log10,
    Atan2, Sinh, Cosh, Tanh, Asinh, Acosh, Atanh, Minimum, Maximum, Log1p, Expm1, Cbrt, Log2,
    Factorial, DoubleFactorial, LogFactorial, Perm, Comb, Gamma, LogGamma, Beta, LogBeta, Erf, Erfc, BesselJ, BesselY
};

inline constexpr const wchar_t* SpecialNames[]={L"factorial",L"doublefactorial",L"logfactorial",L"perm",L"comb",L"gamma",L"loggamma",L"beta",L"logbeta",L"erf",L"erfc",L"besselj",L"bessely"};
inline constexpr const wchar_t* SpecialName(FunctionKind kind) noexcept {
    auto i=unsigned(kind)-unsigned(FunctionKind::Factorial);
    return i<sizeof(SpecialNames)/sizeof(*SpecialNames)?SpecialNames[i]:nullptr;
}

struct AstNode
{
    enum class Kind { Constant, Variable, Unary, Binary, FunctionCall };

    Kind kind = Kind::Constant;
    double constant = 0.0;
    VariableIdentifier variable = VariableIdentifier::X;
    UnaryOperator unary = UnaryOperator::Plus;
    BinaryOperator binary = BinaryOperator::Add;
    FunctionKind function = FunctionKind::Sin;
    std::unique_ptr<AstNode> left;
    std::unique_ptr<AstNode> right;
};

struct ExpressionAst
{
    std::unique_ptr<AstNode> root;
    explicit operator bool() const noexcept { return root != nullptr; }
};

enum class ParseError
{
    None,
    UnexpectedToken,
    UnexpectedEnd,
    InvalidNumber,
    UnknownIdentifier,
    UnknownFunction,
    InvalidArity,
    MissingClosingParenthesis,
    UnexpectedClosingParenthesis,
    MissingClosingDelimiter,
    MismatchedDelimiter,
    RecursionLimit
};

struct ParseExpressionResult
{
    bool valid = false;
    ExpressionAst ast;
    ParseError error = ParseError::None;
    std::size_t errorPosition = 0;
};

enum class EvaluationError
{
    None,
    MissingVariable,
    DivisionByZero,
    DomainError,
    Overflow,
    NonFiniteResult,
    Underflow
};

struct VariableBindings
{
    std::array<std::optional<double>, 4> values{};

    void Set(VariableIdentifier variable, double value) noexcept
    {
        values[static_cast<std::size_t>(variable)] = value;
    }
    [[nodiscard]] std::optional<double> Get(
        VariableIdentifier variable) const noexcept
    {
        return values[static_cast<std::size_t>(variable)];
    }
};

struct EvaluationResult
{
    bool valid = false;
    double value = 0.0;
    EvaluationError error = EvaluationError::None;
};

inline constexpr std::size_t kMaximumParseDepth = 128;

// Function and constant names are case-insensitive. Mathematical expressions
// share one AST authority and recognize x/y/z/t as typed variables.
// Positions are zero-based wchar_t offsets in the original expression.
ParseExpressionResult ParseExpression(std::wstring_view expression);
// Opt-in scalar constants: expression;gain=2;bias=-1. No textual substitution.
ParseExpressionResult ParseBoundExpression(std::wstring_view expression, bool allowTime=false);
EvaluationResult EvaluateExpression(const ExpressionAst& ast, double x) noexcept;
EvaluationResult EvaluateExpression(const ExpressionAst& ast,
    const VariableBindings& variables) noexcept;
[[nodiscard]] std::vector<VariableIdentifier> CollectVariables(
    const ExpressionAst& ast);
}
