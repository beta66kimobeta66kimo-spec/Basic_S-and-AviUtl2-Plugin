#include "FunctionExpression.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>

using namespace FunctionExpression;

namespace
{
bool Near(double left, double right, double epsilon = 1.0e-12)
{
    return std::abs(left - right) <= epsilon;
}

EvaluationResult Evaluate(std::wstring_view expression, double x = 0.0)
{
    const auto parsed = ParseExpression(expression);
    assert(parsed.valid);
    return EvaluateExpression(parsed.ast, x);
}

void ExpectValue(std::wstring_view expression, double expected, double x = 0.0,
    double epsilon = 1.0e-12)
{
    const auto result = Evaluate(expression, x);
    assert(result.valid);
    assert(Near(result.value, expected, epsilon));
}

void ExpectParseError(std::wstring_view expression, ParseError expected)
{
    const auto result = ParseExpression(expression);
    assert(!result.valid);
    assert(result.error == expected);
    assert(result.errorPosition <= expression.size());
}

void ExpectEvaluationError(std::wstring_view expression, EvaluationError expected)
{
    const auto result = Evaluate(expression);
    assert(!result.valid);
    assert(result.error == expected);
}
}

int main()
{
    ExpectValue(L"factorial(0)+doublefactorial(7)",106);
    ExpectValue(L"logfactorial(5)",std::log(120.));
    ExpectValue(L"perm(8,2)+comb(8,2)",84);
    ExpectValue(L"gamma(0.5)",std::sqrt(std::acos(-1.)));
    ExpectValue(L"loggamma(-0.5)",std::log(2*std::sqrt(std::acos(-1.))));
    ExpectValue(L"beta(2,3)",1./12);
    ExpectValue(L"logbeta(2,3)",-std::log(12.));
    ExpectValue(L"erf(1)",.8427007929497149);
    ExpectValue(L"erfc(1)",.15729920705028513);
    ExpectValue(L"besselj(0,1)",.7651976865579666);
    ExpectValue(L"bessely(0,1)",.08825696421567696);
    for(auto s:{L"gamma(-1)",L"beta(0,1)",L"comb(3,4)",L"factorial(.5)",L"bessely(0,0)"})
        ExpectEvaluationError(s,EvaluationError::DomainError);
    ExpectEvaluationError(L"erfc(100)",EvaluationError::Underflow);
    ExpectEvaluationError(L"factorial(171)",EvaluationError::Overflow);
    // Arithmetic, precedence, right associativity, and mathematical unary-minus.
    ExpectValue(L"1+2*3", 7);
    ExpectValue(L"(1+2)*3", 9);
    ExpectValue(L"[1+2]*3", 9);
    ExpectValue(L"{1+2}*3", 9);
    ExpectValue(L"{[(x+1)^2+3]/2}", 6.0, 2.0);
    ExpectValue(L"[x+{2*(x+1)}]", 8.0, 2.0);
    ExpectValue(L"{sin(x)+[cos(x)*2]}", 2.0, 0.0);
    ExpectValue(L"2^3^2", 512);
    ExpectValue(L"-x^2", -4, 2);
    ExpectValue(L"(-x)^2", 4, 2);

    // Variable and immutable parse-once/evaluate-many AST.
    ExpectValue(L"x", 4, 4);
    ExpectValue(L"x+1", 5, 4);
    ExpectValue(L"x*x", 16, 4);
    ExpectValue(L"x^2", 16, 4);
    const auto reusable = ParseExpression(L"x^2+1");
    assert(reusable.valid);
    assert(Near(EvaluateExpression(reusable.ast, 2).value, 5));
    assert(Near(EvaluateExpression(reusable.ast, 3).value, 10));

    const double pi = std::acos(-1.0);
    ExpectValue(L"pi", pi);
    ExpectValue(L"π", pi);
    ExpectValue(L"e", std::exp(1.0));
    ExpectValue(L"pi-π", 0);

    ExpectValue(L"sin(0)", 0);
    ExpectValue(L"cos(0)", 1);
    ExpectValue(L"tan(0)", 0);
    ExpectValue(L"sin(pi/2)", 1);
    ExpectValue(L"asin(1)", pi / 2);
    ExpectValue(L"acos(1)", 0);
    ExpectValue(L"atan(0)", 0);
    ExpectValue(L"min(-2,3)",-2);
    ExpectValue(L"max(-4,min(2,3))",2);
    ExpectValue(L"min(1,max(0,acos(1)))",0);
    ExpectParseError(L"min(2)", ParseError::InvalidArity);
    ExpectParseError(L"max(1,2,3)", ParseError::InvalidArity);
    ExpectValue(L"atan2(1,-1)", .75*std::acos(-1.));
    ExpectValue(L"asinh(sinh(-2))", -2);
    ExpectValue(L"log1p(expm1(0.5))",0.5);
    ExpectValue(L"log2(8)+cbrt(-27)",0);
    ExpectValue(L"expm1(0)+pi",std::acos(-1.0));
    ExpectValue(L"acosh(cosh(2))", 2);
    ExpectValue(L"atanh(tanh(1))", 1);
    for (auto invalid : {L"atan2(0,0)", L"atanh(-1)", L"acosh(.5)", L"sinh(10000)", L"max(0,acos(2))", L"min(1/0,2)"})
        assert(!Evaluate(invalid).valid);
    ExpectParseError(L"atan2(1)", ParseError::InvalidArity);
    ExpectValue(L"sqrt(abs(-4))", 2);
    ExpectValue(L"ln(e)", 1);
    ExpectValue(L"log(100)", 2);
    ExpectValue(L"log10(pow(10,3))",3);
    ExpectValue(L"pow(-2,3)",-8);
    ExpectParseError(L"pow(3)",ParseError::InvalidArity);
    ExpectEvaluationError(L"pow(-1,.5)",EvaluationError::DomainError);
    ExpectValue(L"sin(cos(0))", std::sin(1.0));
    ExpectValue(L"exp(-x^2)", std::exp(-4.0), 2);

    ExpectValue(L"2^-3", 0.125);
    ExpectValue(L"4^0.5", 2);
    ExpectValue(L"(-2)^2", 4);
    ExpectValue(L"(-2)^3", -8);
    ExpectEvaluationError(L"(-2)^0.5", EvaluationError::DomainError);
    ExpectEvaluationError(L"0^0", EvaluationError::DomainError);
    ExpectEvaluationError(L"0^-1", EvaluationError::DivisionByZero);

    ExpectEvaluationError(L"sqrt(-1)", EvaluationError::DomainError);
    ExpectEvaluationError(L"ln(0)", EvaluationError::DomainError);
    ExpectEvaluationError(L"log(-1)", EvaluationError::DomainError);
    ExpectEvaluationError(L"asin(2)", EvaluationError::DomainError);
    ExpectEvaluationError(L"acos(-2)", EvaluationError::DomainError);
    ExpectEvaluationError(L"1/0", EvaluationError::DivisionByZero);
    ExpectEvaluationError(L"exp(10000)", EvaluationError::Overflow);
    const auto invalidX = ParseExpression(L"x");
    assert(invalidX.valid);
    assert(EvaluateExpression(invalidX.ast,
        std::numeric_limits<double>::quiet_NaN()).error == EvaluationError::NonFiniteResult);

    ExpectParseError(L"", ParseError::UnexpectedEnd);
    ExpectParseError(L"+", ParseError::UnexpectedEnd);
    ExpectParseError(L"1+", ParseError::UnexpectedEnd);
    ExpectParseError(L"(1+2", ParseError::MissingClosingParenthesis);
    ExpectParseError(L"1+2)", ParseError::UnexpectedClosingParenthesis);
    ExpectParseError(L"[x+1)", ParseError::MismatchedDelimiter);
    ExpectParseError(L"{x+1]", ParseError::MismatchedDelimiter);
    ExpectParseError(L"(x+1}", ParseError::MismatchedDelimiter);
    ExpectParseError(L"[x+1", ParseError::MissingClosingDelimiter);
    ExpectParseError(L"{x+1", ParseError::MissingClosingDelimiter);
    assert(!ParseExpression(L"sin[x]").valid);
    assert(!ParseExpression(L"sin{x}").valid);
    ExpectValue(L"2x", 6.0, 3.0);
    ExpectValue(L"3(x+1)", 9.0, 2.0);
    ExpectValue(L"pi x", 2.0 * pi, 2.0);
    ExpectValue(L"2sin(x)", 2.0, pi / 2.0);
    ExpectParseError(L"sin()", ParseError::InvalidArity);
    ExpectParseError(L"sin(x,2)", ParseError::InvalidArity);
    ExpectParseError(L"unknown(x)", ParseError::UnknownFunction);
    ExpectParseError(L"abc", ParseError::UnknownIdentifier);
    const auto typedVariables = ParseExpression(L"X+y+z+t");
    assert(typedVariables.valid);
    VariableBindings typedBindings;
    typedBindings.Set(VariableIdentifier::X, 1.0);
    typedBindings.Set(VariableIdentifier::Y, 2.0);
    typedBindings.Set(VariableIdentifier::Z, 3.0);
    typedBindings.Set(VariableIdentifier::T, 4.0);
    assert(Near(EvaluateExpression(typedVariables.ast, typedBindings).value,
        10.0));
    ExpectParseError(L"1e", ParseError::InvalidNumber);
    assert(!ParseExpression(L"1..2").valid);
    assert(!ParseExpression(L"x=1").valid);
    assert(!ParseExpression(L"x>0").valid);

    ExpectValue(L" SIN ( PI / 2 ) ", 1);
    ExpectValue(L"1e3", 1000);
    ExpectValue(L"1E-3", 0.001);
    ExpectValue(L"2.5e+2", 250);
    ExpectValue(L".5 + 2.", 2.5);

    std::wstring reasonable = L"x";
    for (int index = 0; index < 64; ++index) reasonable = L"(" + reasonable + L")";
    assert(ParseExpression(reasonable).valid);
    std::wstring excessive = L"x";
    for (std::size_t index = 0; index < kMaximumParseDepth + 1; ++index)
        excessive = L"(" + excessive + L")";
    ExpectParseError(excessive, ParseError::RecursionLimit);

    // Typed AST is observable and evaluation does not mutate it.
    const auto typed = ParseExpression(L"sin(x)+2");
    assert(typed.valid && typed.ast.root->kind == AstNode::Kind::Binary);
    assert(typed.ast.root->left->kind == AstNode::Kind::FunctionCall);
    assert(typed.ast.root->right->kind == AstNode::Kind::Constant);
    return 0;
}
