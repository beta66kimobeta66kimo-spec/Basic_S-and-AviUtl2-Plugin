#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

namespace FunctionExpression
{
enum class UnaryOperator { Plus, Minus };
enum class BinaryOperator { Add, Subtract, Multiply, Divide, Power };
enum class FunctionKind
{
    Sin, Cos, Tan, Asin, Acos, Atan, Sqrt, Abs, Exp, Ln, Log10
};

struct AstNode
{
    enum class Kind { Constant, Variable, Unary, Binary, FunctionCall };

    Kind kind = Kind::Constant;
    double constant = 0.0;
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
    DivisionByZero,
    DomainError,
    Overflow,
    NonFiniteResult
};

struct EvaluationResult
{
    bool valid = false;
    double value = 0.0;
    EvaluationError error = EvaluationError::None;
};

inline constexpr std::size_t kMaximumParseDepth = 128;

// Function and constant names are case-insensitive. The only variable is x.
// Positions are zero-based wchar_t offsets in the original expression.
ParseExpressionResult ParseExpression(std::wstring_view expression);
EvaluationResult EvaluateExpression(const ExpressionAst& ast, double x) noexcept;
}
