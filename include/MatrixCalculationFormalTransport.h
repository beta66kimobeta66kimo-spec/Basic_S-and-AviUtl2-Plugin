#pragma once

#include "MatrixCalculationSequence.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <type_traits>

namespace Mathematics::CalculationFormalTransport
{
inline constexpr std::uint32_t kHeaderMagic = 0x48434d42u;
inline constexpr std::uint32_t kChunkMagic = 0x43434d42u;
inline constexpr std::uint32_t kLegacyVersion = 1;
inline constexpr std::uint32_t kMatrixOperandVersion = 2;
inline constexpr std::uint32_t kParameterVersion = 3;
inline constexpr std::uint32_t kScalarOperandVersion = 4;
inline constexpr std::uint32_t kVersion = 5;
inline constexpr std::uint32_t kMatrixOperandMagic = 0x42434d42u;
inline constexpr std::uint32_t kParameterMagic = 0x50434d42u;
inline constexpr std::uint32_t kScalarOperandMagic = 0x53434d42u;
inline constexpr std::uint32_t kCommit = 0x54434d42u;
inline constexpr std::size_t kChunkCount = 2;
inline constexpr std::size_t kOperationsPerChunk = 4;
inline constexpr const wchar_t* kHeaderItemName =
    L"Workflow Matrix Calculation Header";
inline constexpr std::array<const wchar_t*, kChunkCount> kChunkItemNames{
    L"Workflow Matrix Calculation Operations 1",
    L"Workflow Matrix Calculation Operations 2"};
inline constexpr std::array<const wchar_t*, kChunkCount> kMatrixOperandItemNames{
    L"Workflow Matrix Calculation Matrix B 1",
    L"Workflow Matrix Calculation Matrix B 2"};
inline constexpr std::array<const wchar_t*, kChunkCount> kParameterItemNames{
    L"Workflow Matrix Calculation Parameters 1",
    L"Workflow Matrix Calculation Parameters 2"};
inline constexpr std::array<const wchar_t*, kChunkCount> kScalarOperandItemNames{
    L"Workflow Matrix Calculation Scalar 1",
    L"Workflow Matrix Calculation Scalar 2"};

struct Header
{
    std::uint32_t magic = kHeaderMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, commit = 0, operationCount = 0, chunkCount = 0;
    std::uint64_t nextOperationId = 1;
    double fontSize = 30.0;
};

struct OperationRecord
{
    std::uint64_t id = 0;
    std::uint32_t enabled = 0, type = 0, vectorSource = 0, easing = 0;
    double durationSeconds = 2.0;
    std::uint32_t rows = 0, columns = 0, vectorLength = 0, reserved = 0;
    std::array<double, kMaximumCalculationMatrixRows *
        kMaximumCalculationMatrixColumns> matrix{};
    std::array<double, kMaximumCalculationVectorLength> vector{};
};

struct Chunk
{
    std::uint32_t magic = kChunkMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0, operationCount = 0;
    std::array<OperationRecord, kOperationsPerChunk> operations{};
};

struct MatrixOperandRecord
{
    std::uint64_t operationId = 0;
    std::uint32_t rows = 0, columns = 0, reserved0 = 0, reserved1 = 0;
    std::array<double, kMaximumCalculationMatrixRows *
        kMaximumCalculationMatrixColumns> values{};
};

struct MatrixOperandChunk
{
    std::uint32_t magic = kMatrixOperandMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0, operationCount = 0;
    std::array<MatrixOperandRecord, kOperationsPerChunk> operations{};
};

struct OperationParameterRecord
{
    std::uint64_t operationId = 0;
    std::uint32_t matrixASource = 0;
    std::uint32_t matrixPowerExponent = 2;
};

struct OperationParameterChunk
{
    std::uint32_t magic = kParameterMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0, operationCount = 0;
    std::array<OperationParameterRecord, kOperationsPerChunk> operations{};
};

struct ScalarOperandRecord
{
    std::uint64_t operationId = 0;
    std::uint32_t scalarSource = 0;
    std::uint32_t reserved = 0;
    double manualScalar = 1.0;
};

struct ScalarOperandChunk
{
    std::uint32_t magic = kScalarOperandMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0, operationCount = 0;
    std::array<ScalarOperandRecord, kOperationsPerChunk> operations{};
};

struct TransportSet
{
    Header header{};
    std::array<Chunk, kChunkCount> chunks{};
    std::array<MatrixOperandChunk, kChunkCount> matrixOperandChunks{};
    std::array<OperationParameterChunk, kChunkCount> parameterChunks{};
    std::array<ScalarOperandChunk, kChunkCount> scalarOperandChunks{};
};

static_assert(kChunkCount * kOperationsPerChunk ==
    kMaximumCalculationOperations);
static_assert(std::is_trivially_copyable_v<Header> && sizeof(Header) <= 1024);
static_assert(std::is_trivially_copyable_v<Chunk> && sizeof(Chunk) <= 1024);
static_assert(std::is_trivially_copyable_v<MatrixOperandChunk> &&
    sizeof(MatrixOperandChunk) <= 1024);
static_assert(std::is_trivially_copyable_v<OperationParameterChunk> &&
    sizeof(OperationParameterChunk) <= 1024);
static_assert(std::is_trivially_copyable_v<ScalarOperandChunk> &&
    sizeof(ScalarOperandChunk) <= 1024);

[[nodiscard]] inline TransportSet Unavailable(std::uint64_t generation)
{
    TransportSet result;
    result.header.generation = generation;
    for (std::size_t index = 0; index < result.chunks.size(); ++index)
    {
        result.chunks[index].generation = generation;
        result.chunks[index].chunkIndex = static_cast<std::uint32_t>(index);
        result.matrixOperandChunks[index].generation = generation;
        result.matrixOperandChunks[index].chunkIndex =
            static_cast<std::uint32_t>(index);
        result.parameterChunks[index].generation = generation;
        result.parameterChunks[index].chunkIndex =
            static_cast<std::uint32_t>(index);
        result.scalarOperandChunks[index].generation = generation;
        result.scalarOperandChunks[index].chunkIndex =
            static_cast<std::uint32_t>(index);
    }
    return result;
}

[[nodiscard]] inline bool Encode(const MatrixCalculationSequence& sequence,
    std::uint64_t generation, TransportSet& result)
{
    if (!ValidateMatrixCalculationSequence(sequence) || generation == 0 ||
        sequence.operations.size() > kMaximumCalculationOperations) return false;
    result = Unavailable(generation);
    result.header.operationCount = static_cast<std::uint32_t>(
        sequence.operations.size());
    result.header.chunkCount = sequence.operations.empty() ? 0u :
        static_cast<std::uint32_t>((sequence.operations.size() +
            kOperationsPerChunk - 1) / kOperationsPerChunk);
    result.header.nextOperationId = sequence.nextOperationId;
    result.header.fontSize = sequence.presentation.fontSize;
    for (std::size_t index = 0; index < sequence.operations.size(); ++index)
    {
        const auto& source = sequence.operations[index];
        auto& chunk = result.chunks[index / kOperationsPerChunk];
        auto& record = chunk.operations[index % kOperationsPerChunk];
        auto& operandChunk = result.matrixOperandChunks[
            index / kOperationsPerChunk];
        auto& operandRecord = operandChunk.operations[
            index % kOperationsPerChunk];
        auto& parameterChunk = result.parameterChunks[
            index / kOperationsPerChunk];
        auto& parameterRecord = parameterChunk.operations[
            index % kOperationsPerChunk];
        auto& scalarChunk = result.scalarOperandChunks[
            index / kOperationsPerChunk];
        auto& scalarRecord = scalarChunk.operations[
            index % kOperationsPerChunk];
        record.id = source.id;
        record.enabled = source.enabled ? 1u : 0u;
        record.type = static_cast<std::uint32_t>(source.type);
        const bool matrixResult = IsMatrixResultCalculationOperation(source.type);
        const bool binaryMatrix = IsBinaryMatrixCalculationOperation(source.type);
        const bool matrixVector = source.type ==
            MatrixCalculationOperationType::MatrixVectorMultiply;
        record.vectorSource = static_cast<std::uint32_t>(binaryMatrix
            ? source.matrixMatrix.matrixBSource
            : matrixVector ? source.matrixVector.vectorSource
                           : CalculationOperandSource::Manual);
        record.easing = static_cast<std::uint32_t>(source.easing);
        record.durationSeconds = source.durationSeconds;
        const auto& matrixA = matrixVector ? source.matrixVector.matrix
            : source.matrixMatrix.matrixA;
        record.rows = static_cast<std::uint32_t>(matrixA.Rows());
        record.columns = static_cast<std::uint32_t>(
            matrixA.Columns());
        record.vectorLength = !matrixVector ? 0u : static_cast<std::uint32_t>(
            source.matrixVector.manualVector.size());
        std::copy(matrixA.Values().begin(), matrixA.Values().end(),
            record.matrix.begin());
        if (matrixVector)
            std::copy(source.matrixVector.manualVector.begin(),
                source.matrixVector.manualVector.end(), record.vector.begin());
        else if (binaryMatrix)
        {
            operandRecord.operationId = source.id;
            operandRecord.rows = static_cast<std::uint32_t>(
                source.matrixMatrix.manualMatrixB.Rows());
            operandRecord.columns = static_cast<std::uint32_t>(
                source.matrixMatrix.manualMatrixB.Columns());
            std::copy(source.matrixMatrix.manualMatrixB.Values().begin(),
                source.matrixMatrix.manualMatrixB.Values().end(),
                operandRecord.values.begin());
        }
        parameterRecord.operationId = source.id;
        parameterRecord.matrixASource = static_cast<std::uint32_t>(
            source.matrixASource);
        parameterRecord.matrixPowerExponent = source.matrixPowerExponent;
        scalarRecord.operationId = source.id;
        scalarRecord.scalarSource = static_cast<std::uint32_t>(
            source.scalarSource);
        scalarRecord.manualScalar = source.manualScalar;
        ++chunk.operationCount;
        ++operandChunk.operationCount;
        ++parameterChunk.operationCount;
        ++scalarChunk.operationCount;
    }
    result.header.valid = 1;
    result.header.commit = kCommit;
    return true;
}

[[nodiscard]] inline bool Decode(const TransportSet& source,
    MatrixCalculationSequence& result)
{
    result = {};
    const auto& header = source.header;
    if (!header.valid) return false;
    if (header.magic != kHeaderMagic ||
        (header.version != kLegacyVersion &&
            header.version != kMatrixOperandVersion &&
            header.version != kParameterVersion &&
            header.version != kScalarOperandVersion &&
            header.version != kVersion) ||
        header.commit != kCommit || header.generation == 0 ||
        header.operationCount > kMaximumCalculationOperations ||
        header.chunkCount > kChunkCount ||
        header.chunkCount != (header.operationCount == 0 ? 0u :
            static_cast<std::uint32_t>((header.operationCount +
                kOperationsPerChunk - 1) / kOperationsPerChunk)) ||
        header.nextOperationId == 0 || !std::isfinite(header.fontSize))
        return false;
    result.nextOperationId = header.nextOperationId;
    result.presentation.fontSize = header.fontSize;
    for (std::size_t chunkIndex = 0; chunkIndex < header.chunkCount;
        ++chunkIndex)
    {
        const auto& chunk = source.chunks[chunkIndex];
        const std::size_t expected = (std::min)(kOperationsPerChunk,
            static_cast<std::size_t>(header.operationCount) -
                chunkIndex * kOperationsPerChunk);
        if (chunk.magic != kChunkMagic || chunk.version != header.version ||
            chunk.generation != header.generation ||
            chunk.chunkIndex != chunkIndex || chunk.operationCount != expected)
            return false;
        if (header.version >= kMatrixOperandVersion)
        {
            const auto& operandChunk = source.matrixOperandChunks[chunkIndex];
            if (operandChunk.magic != kMatrixOperandMagic ||
                operandChunk.version != header.version ||
                operandChunk.generation != header.generation ||
                operandChunk.chunkIndex != chunkIndex ||
                operandChunk.operationCount != expected) return false;
        }
        for (std::size_t local = 0; local < expected; ++local)
        {
            const auto& record = chunk.operations[local];
            const auto maximumType = header.version == kLegacyVersion
                ? MatrixCalculationOperationType::MatrixVectorMultiply
                : header.version == kMatrixOperandVersion
                ? MatrixCalculationOperationType::MatrixMatrixMultiply
                : header.version == kParameterVersion
                ? MatrixCalculationOperationType::MatrixPower
                : header.version == kScalarOperandVersion
                ? MatrixCalculationOperationType::MatrixTrace
                : MatrixCalculationOperationType::MatrixInverse;
            if (record.id == 0 || record.enabled > 1 ||
                record.type > static_cast<std::uint32_t>(maximumType) ||
                record.vectorSource > static_cast<std::uint32_t>(
                    CalculationOperandSource::PreviousResult) ||
                record.easing > static_cast<std::uint32_t>(
                    Animation::AnimationCurve::EaseInOut) ||
                record.rows == 0 || record.rows > kMaximumCalculationMatrixRows ||
                record.columns == 0 ||
                record.columns > kMaximumCalculationMatrixColumns ||
                !std::isfinite(record.durationSeconds)) return false;
            const auto typedType = static_cast<MatrixCalculationOperationType>(
                record.type);
            const bool matrixResult = IsMatrixResultCalculationOperation(typedType);
            const bool matrixVector = typedType ==
                MatrixCalculationOperationType::MatrixVectorMultiply;
            const bool binaryMatrix = IsBinaryMatrixCalculationOperation(typedType);
            if ((matrixVector && (record.vectorLength == 0 ||
                    record.vectorLength > kMaximumCalculationVectorLength)) ||
                (!matrixVector && record.vectorLength != 0)) return false;
            const std::size_t matrixCount = static_cast<std::size_t>(record.rows) *
                static_cast<std::size_t>(record.columns);
            std::vector<double> matrix(record.matrix.begin(),
                record.matrix.begin() + matrixCount);
            std::vector<double> vector(record.vector.begin(),
                record.vector.begin() + record.vectorLength);
            if (!std::all_of(matrix.begin(), matrix.end(),
                    [](double value) { return std::isfinite(value); }) ||
                !std::all_of(vector.begin(), vector.end(),
                    [](double value) { return std::isfinite(value); })) return false;
            MatrixCalculationOperation operation;
            operation.id = record.id;
            operation.enabled = record.enabled != 0;
            operation.type = static_cast<MatrixCalculationOperationType>(
                record.type);
            operation.durationSeconds = record.durationSeconds;
            operation.easing = static_cast<Animation::AnimationCurve>(
                record.easing);
            if (matrixVector)
            {
                operation.matrixVector.matrix = MatrixData(record.rows,
                    record.columns, std::move(matrix));
                operation.matrixVector.vectorSource =
                    static_cast<CalculationOperandSource>(record.vectorSource);
                operation.matrixVector.manualVector = std::move(vector);
            }
            else
            {
                operation.matrixMatrix.matrixA = MatrixData(record.rows,
                    record.columns, std::move(matrix));
                if (binaryMatrix)
                {
                    const auto& operandChunk = source.matrixOperandChunks[chunkIndex];
                    const auto& operand = operandChunk.operations[local];
                    if (operand.operationId != record.id || operand.rows == 0 ||
                        operand.rows > kMaximumCalculationMatrixRows ||
                        operand.columns == 0 ||
                        operand.columns > kMaximumCalculationMatrixColumns)
                        return false;
                    const std::size_t operandCount =
                        static_cast<std::size_t>(operand.rows) * operand.columns;
                    std::vector<double> matrixB(operand.values.begin(),
                        operand.values.begin() + operandCount);
                    if (!std::all_of(matrixB.begin(), matrixB.end(),
                        [](double value) { return std::isfinite(value); }))
                        return false;
                    operation.matrixMatrix.matrixBSource =
                        static_cast<CalculationOperandSource>(record.vectorSource);
                    operation.matrixMatrix.manualMatrixB = MatrixData(operand.rows,
                        operand.columns, std::move(matrixB));
                }
            }
            if (header.version >= kParameterVersion)
            {
                const auto& parameters = source.parameterChunks[chunkIndex];
                if (parameters.magic != kParameterMagic ||
                    parameters.version != header.version ||
                    parameters.generation != header.generation ||
                    parameters.chunkIndex != chunkIndex ||
                    parameters.operationCount != expected) return false;
                const auto& parameter = parameters.operations[local];
                if (parameter.operationId != record.id ||
                    parameter.matrixASource > static_cast<std::uint32_t>(
                        CalculationOperandSource::PreviousResult) ||
                    parameter.matrixPowerExponent > 8) return false;
                operation.matrixASource = static_cast<CalculationOperandSource>(
                    parameter.matrixASource);
                operation.matrixPowerExponent = parameter.matrixPowerExponent;
            }
            if (header.version >= kScalarOperandVersion)
            {
                const auto& scalars = source.scalarOperandChunks[chunkIndex];
                if (scalars.magic != kScalarOperandMagic ||
                    scalars.version != header.version ||
                    scalars.generation != header.generation ||
                    scalars.chunkIndex != chunkIndex ||
                    scalars.operationCount != expected) return false;
                const auto& scalar = scalars.operations[local];
                if (scalar.operationId != record.id ||
                    scalar.scalarSource > static_cast<std::uint32_t>(
                        CalculationOperandSource::PreviousResult) ||
                    !std::isfinite(scalar.manualScalar)) return false;
                operation.scalarSource = static_cast<CalculationOperandSource>(
                    scalar.scalarSource);
                operation.manualScalar = scalar.manualScalar;
            }
            result.operations.push_back(std::move(operation));
        }
    }
    return ValidateMatrixCalculationSequence(result);
}
}
