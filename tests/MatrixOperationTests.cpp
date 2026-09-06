#include "MatrixOperation.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace MatrixOperations;

namespace
{

void Require(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

MatrixData M(std::size_t rows, std::size_t columns,
    std::initializer_list<double> values)
{
    return MatrixData(rows, columns, std::vector<double>(values));
}

void RequireMatrix(const MatrixData& actual, std::size_t rows,
    std::size_t columns, std::initializer_list<double> expected,
    const std::string& message)
{
    Require(actual.IsValid(), message + " is valid");
    Require(actual.Rows() == rows && actual.Columns() == columns,
        message + " dimensions");
    Require(actual.Values().size() == expected.size(), message + " value count");
    std::size_t index = 0;
    for (double value : expected)
    {
        Require(std::abs(actual.Values()[index++] - value) < 1e-10,
            message + " values");
    }
}

const MatrixData& Result(const MatrixOperationHistory& history)
{
    Require(history.CurrentStep().result.has_value(), "result is available");
    return *history.CurrentStep().result;
}

MatrixOperationHistory MultiplyHistory(const MatrixData& a, const MatrixData& b)
{
    MatrixOperationHistory history;
    history.SetInitialMatrix(a);
    history.SetInputB(b);
    return history;
}

void TestMultiplication()
{
    auto one = MultiplyHistory(M(1, 1, {3}), M(1, 1, {4}));
    RequireMatrix(Result(one), 1, 1, {12}, "1x1 multiply");

    auto square = MultiplyHistory(M(2, 2, {1, 2, 3, 4}),
        M(2, 2, {5, 6, 7, 8}));
    RequireMatrix(Result(square), 2, 2, {19, 22, 43, 50}, "2x2 multiply");

    auto rectangular = MultiplyHistory(M(2, 3, {1, 2, 3, 4, 5, 6}),
        M(3, 4, {1, 0, 2, 1, 0, 1, 3, 2, 1, 1, 0, 1}));
    RequireMatrix(Result(rectangular), 2, 4,
        {4, 5, 8, 8, 10, 11, 23, 20}, "rectangular multiply");

    auto negative = MultiplyHistory(M(1, 2, {-2, 3}), M(2, 1, {4, -5}));
    RequireMatrix(Result(negative), 1, 1, {-23}, "negative multiply");
    auto zero = MultiplyHistory(M(1, 2, {0, 0}), M(2, 2, {3, 4, 5, 6}));
    RequireMatrix(Result(zero), 1, 2, {0, 0}, "zero multiply");
    auto identity = MultiplyHistory(M(2, 2, {8, 9, 10, 11}),
        M(2, 2, {1, 0, 0, 1}));
    RequireMatrix(Result(identity), 2, 2, {8, 9, 10, 11}, "identity multiply");

    auto mismatch = MultiplyHistory(M(2, 3, {1, 2, 3, 4, 5, 6}),
        M(2, 1, {1, 2}));
    Require(mismatch.CurrentStep().validation.code ==
        MatrixValidationCode::DimensionMismatch, "dimension mismatch rejected");
    Require(!mismatch.CurrentStep().result, "mismatch has no fake result");

    MatrixOperationHistory empty;
    Require(empty.CurrentStep().validation.code == MatrixValidationCode::MissingA,
        "empty state reports MissingA");
    empty.SetInputA(MatrixData(2, 2, {1}));
    Require(empty.CurrentStep().validation.code == MatrixValidationCode::InvalidShape,
        "malformed A rejected");
    empty.SetInitialMatrix(M(1, 1, {1}));
    Require(empty.CurrentStep().validation.code == MatrixValidationCode::MissingB,
        "missing B rejected");

    auto nonFinite = MultiplyHistory(
        M(1, 1, {(std::numeric_limits<double>::quiet_NaN)()}), M(1, 1, {1}));
    Require(nonFinite.CurrentStep().validation.code ==
        MatrixValidationCode::NonFiniteInput, "non-finite input rejected");
    auto overflow = MultiplyHistory(
        M(1, 1, {(std::numeric_limits<double>::max)()}), M(1, 1, {2}));
    Require(overflow.CurrentStep().validation.code ==
        MatrixValidationCode::NonFiniteResult, "non-finite result rejected");
}

void TestRecalculationAndDimensions()
{
    auto history = MultiplyHistory(M(1, 2, {1, 2}), M(2, 1, {3, 4}));
    RequireMatrix(Result(history), 1, 1, {11}, "initial live result");
    history.SetInputA(M(1, 2, {2, 3}));
    RequireMatrix(Result(history), 1, 1, {18}, "A edit recalculates");
    history.SetInputB(M(2, 1, {5, 6}));
    RequireMatrix(Result(history), 1, 1, {28}, "B edit recalculates");
    const auto first = history.CurrentResult();
    history.Recalculate();
    Require(first && history.CurrentResult() &&
        first->Values() == history.CurrentResult()->Values(),
        "same inputs are deterministic");
    history.SetInputB(M(3, 1, {1, 2, 3}));
    Require(!history.CurrentResult(), "invalid edit clears stale result");

    const auto& dimensions = history.CurrentStep().dimensions;
    Require(dimensions.aRows == 1 && dimensions.aColumns == 2 &&
        dimensions.bRows == 3 && dimensions.bColumns == 1 &&
        dimensions.resultRows == 0 && dimensions.resultColumns == 0,
        "dimension metadata is derived even when invalid");
}

void TestReordering()
{
    auto rowsA = MultiplyHistory(M(3, 2, {1, 2, 3, 4, 5, 6}),
        M(2, 1, {1, 10}));
    Require(rowsA.MoveRow(MatrixOperand::A, 2, 0), "move A row accepted");
    RequireMatrix(rowsA.CurrentStep().inputA, 3, 2,
        {5, 6, 1, 2, 3, 4}, "A rows physically reordered");
    RequireMatrix(Result(rowsA), 3, 1, {65, 21, 43}, "A row move changes result");

    auto rowsB = MultiplyHistory(M(1, 2, {1, 10}), M(2, 2, {1, 2, 3, 4}));
    Require(rowsB.MoveRow(MatrixOperand::B, 1, 0), "move B row accepted");
    RequireMatrix(*rowsB.CurrentStep().inputB, 2, 2, {3, 4, 1, 2},
        "B rows physically reordered");
    RequireMatrix(Result(rowsB), 1, 2, {13, 24}, "B row move changes result");
    Require(!rowsB.MoveRow(MatrixOperand::B, 9, 0), "invalid row rejected");

    auto columnsA = MultiplyHistory(M(1, 2, {1, 10}), M(2, 1, {2, 3}));
    Require(columnsA.MoveColumn(MatrixOperand::A, 1, 0), "move A column accepted");
    RequireMatrix(columnsA.CurrentStep().inputA, 1, 2, {10, 1},
        "A columns physically reordered");
    RequireMatrix(Result(columnsA), 1, 1, {23}, "A column move changes result");

    auto columnsB = MultiplyHistory(M(1, 2, {1, 2}), M(2, 3, {1, 2, 3, 4, 5, 6}));
    Require(columnsB.MoveColumn(MatrixOperand::B, 2, 0), "move B column accepted");
    RequireMatrix(*columnsB.CurrentStep().inputB, 2, 3, {3, 1, 2, 6, 4, 5},
        "B columns physically reordered");
    RequireMatrix(Result(columnsB), 1, 3, {15, 9, 12},
        "B column move changes result");
    Require(!columnsB.MoveColumn(MatrixOperand::A, 5, 0),
        "invalid column rejected");
}

void TestHistoryAndSnapshots()
{
    MatrixOperationHistory history;
    Require(history.StepCount() == 1 && history.CurrentIndex() == 0,
        "initial step exists");
    history.SetInitialMatrix(M(1, 1, {2}));
    history.SetInputB(M(1, 1, {3}));
    RequireMatrix(Result(history), 1, 1, {6}, "step 0 result");
    const MatrixData sourceStepResult = Result(history);
    Require(history.Apply(), "valid result applies");
    Require(history.StepCount() == 2 && history.CurrentIndex() == 1,
        "Apply creates next step");
    RequireMatrix(history.CurrentStep().inputA, 1, 1, {6},
        "next A is previous result");
    Require(!history.CurrentStep().inputB &&
        history.CurrentStep().validation.code == MatrixValidationCode::MissingB,
        "new step B is safely unconfigured");
    Require(history.LatestAppliedMatrix().has_value(), "latest applied exposed");
    RequireMatrix(*history.LatestAppliedMatrix(), 1, 1, {6},
        "latest applied is committed result");

    history.SetInputB(M(1, 1, {4}));
    RequireMatrix(Result(history), 1, 1, {24}, "step 1 result");
    Require(history.Previous(), "Previous succeeds");
    RequireMatrix(history.CurrentStep().inputA, 1, 1, {2}, "Previous restores A");
    RequireMatrix(*history.CurrentStep().inputB, 1, 1, {3}, "Previous restores B");
    RequireMatrix(Result(history), 1, 1, {6}, "Previous restores Result");
    Require(history.CurrentStep().dimensions.resultRows == 1,
        "Previous restores metadata");
    Require(history.CurrentStep().validation.IsValid(),
        "Previous restores validation");
    Require(history.Next(), "Next succeeds");
    RequireMatrix(history.CurrentStep().inputA, 1, 1, {6}, "Next restores complete step");

    history.SetInputA(M(1, 1, {7}));
    RequireMatrix(sourceStepResult, 1, 1, {6}, "copied old result remains stable");
    Require(history.Previous(), "previous after current edit");
    RequireMatrix(history.CurrentStep().inputA, 1, 1, {2},
        "editing current A did not mutate prior step");
    RequireMatrix(*history.CurrentStep().inputB, 1, 1, {3},
        "editing current B did not mutate prior B");

    auto output = history.CurrentResult();
    Require(output.has_value(), "output snapshot available");
    output = M(1, 1, {999});
    RequireMatrix(Result(history), 1, 1, {6},
        "output snapshot cannot mutate internal result");
}

void TestForwardBranching()
{
    auto history = MultiplyHistory(M(1, 1, {2}), M(1, 1, {2}));
    Require(history.Apply(), "0 to 1");
    history.SetInputB(M(1, 1, {3}));
    Require(history.Apply(), "1 to 2");
    Require(history.StepCount() == 3, "three-step history");
    Require(history.Previous(), "return to step 1");
    history.SetInputB(M(1, 1, {4}));
    Require(history.StepCount() == 2 && !history.CanGoNext(),
        "editing older step truncates forward branch");
    RequireMatrix(Result(history), 1, 1, {16}, "edited branch recalculated");
    Require(history.Apply(), "replacement branch applies");
    Require(history.StepCount() == 3 && !history.CanGoNext(),
        "replacement step is the only forward branch");
    RequireMatrix(history.CurrentStep().inputA, 1, 1, {16},
        "replacement branch uses new result");
}

void TestSourceAndMultiInstanceSafety()
{
    const MatrixData source = M(2, 2, {1, 2, 3, 4});
    const MatrixData b = M(2, 1, {1, 1});
    auto history = MultiplyHistory(source, b);
    Require(history.MoveRow(MatrixOperand::A, 1, 0), "input reorder succeeds");
    RequireMatrix(source, 2, 2, {1, 2, 3, 4}, "source remains immutable");
    RequireMatrix(b, 2, 1, {1, 1}, "B source remains immutable");

    auto first = MultiplyHistory(M(1, 1, {2}), M(1, 1, {3}));
    auto second = MultiplyHistory(M(1, 1, {5}), M(1, 1, {7}));
    Require(first.Apply(), "first instance applies");
    Require(second.CurrentIndex() == 0 && second.StepCount() == 1,
        "applying first does not change second");
    Require(first.Previous(), "first history navigation remains available");
    Require(second.CurrentIndex() == 0, "first navigation does not change second");
    RequireMatrix(Result(second), 1, 1, {35}, "distinct second result preserved");
}

void TestReset()
{
    auto history = MultiplyHistory(M(1, 1, {2}), M(1, 1, {3}));
    Require(history.Apply(), "pre-reset apply");
    history.Reset();
    Require(history.StepCount() == 1 && history.CurrentIndex() == 0,
        "Reset returns to one empty step");
    Require(!history.CurrentResult() && !history.LatestAppliedMatrix(),
        "Reset clears current and applied results");
    Require(history.CurrentStep().validation.code == MatrixValidationCode::MissingA,
        "Reset validation is safe empty state");
    history.SetInitialMatrix(M(1, 2, {4, 5}));
    history.SetInputB(M(2, 1, {2, 3}));
    RequireMatrix(Result(history), 1, 1, {23}, "SetInitialMatrix works after Reset");
}

} // namespace

int main()
{
    TestMultiplication();
    TestRecalculationAndDimensions();
    TestReordering();
    TestHistoryAndSnapshots();
    TestForwardBranching();
    TestSourceAndMultiInstanceSafety();
    TestReset();
    std::cout << "MatrixOperationTests PASS\n";
    return 0;
}
