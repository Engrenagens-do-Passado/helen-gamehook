#pragma once
#include "Int32PayloadLayout.h"
#include "NumericStateSource.h"

namespace helen::script {
/** @brief Assembles raw state from a complete captured payload and independent native observations using pack-owned source order. */
class NumericStateProjection final {
private:
    /** @brief Required immutable approved layout must outlive the projection. */
    const Int32PayloadLayout& Layout;
    /** @brief Exact number of native observations required even when a particular field reads the payload. */
    const std::size_t ObservationCount;
    /** @brief Ordered output sources, all validated against their approved input bounds. */
    const std::vector<NumericStateSource> Sources;
public:
    /** @brief Parses an exact bounded source declaration without reading engine memory or granting write authority. */
    static NumericStateProjection Parse(std::string_view json,const Int32PayloadLayout& layout);
    /** @brief Requires complete captured inputs and exact signed integer observations; returns owned raw values without normalization or inferred defaults. */
    std::vector<double> Project(std::span<const std::byte> payload,std::span<const double> observations) const;
    /** @brief Returns one bounded immutable source descriptor so independent reads need not capture unrelated observations. */
    const NumericStateSource& RequireSource(std::uint32_t field) const;
private:
    /** @brief Retains the required native layout and validated source order without capturing process state. */
    NumericStateProjection(const Int32PayloadLayout& layout,std::size_t observationCount,std::vector<NumericStateSource> sources);
};
}
