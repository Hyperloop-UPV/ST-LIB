#pragma once

#include "ST-LIB_HIGH/Protections/ProtectionConcepts.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionErrors.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"

namespace Protections {

template <typename T> struct BelowRuleConfig {
    T fault_threshold{};
    bool is_fault = true;
};

template <typename T> struct AboveRuleConfig {
    T fault_threshold{};
    bool is_fault = true;
};

template <typename T> struct RangeRuleConfig {
    T low{};
    T high{};
    bool is_fault = true;
};

template <typename T> struct EqualsRuleConfig {
    T expected{};
    bool is_fault = true;
};

template <typename T> struct NotEqualsRuleConfig {
    T expected{};
    bool is_fault = true;
};

template <typename T> struct TimeAccumulationRuleConfig {
    T fault_threshold{};
    optional<T> warning_threshold{};
    float time_window_s{0.0f};
    RuleKind condition_kind{RuleKind::ABOVE};
    bool is_fault{true};
    T second_threshold{};
};

template <ProtectionSample T>
using RuleDefinition = variant<
    BelowRuleConfig<T>,
    AboveRuleConfig<T>,
    RangeRuleConfig<T>,
    EqualsRuleConfig<T>,
    NotEqualsRuleConfig<T>,
    TimeAccumulationRuleConfig<T>>;

namespace detail {

template <typename Error, typename Predicate>
constexpr expected<void, Error> validate_runtime(Predicate predicate, Error error) {
    if (!predicate()) {
        return unexpected(error);
    }
    return {};
}

template <typename Error, typename Predicate>
constexpr expected<void, Error>
validate_with_consteval(Predicate predicate, Error error, const char* message) {
    if consteval {
        if (!predicate()) {
            (void)message;
            return unexpected(error);
        }
    }
    return validate_runtime(predicate, error);
}

template <ProtectionSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
validate_range(T low, T high, bool is_fault = true) {
    if (!(low <= high)) {
        return unexpected(RuleConfigError::INVALID_RANGE_THRESHOLDS);
    }
    return RuleDefinition<T>{RangeRuleConfig<T>{
        .low = low,
        .high = high,
        .is_fault = is_fault,
    }};
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> validate_time_accumulation(
    T fault_threshold,
    optional<T> warning_threshold,
    float window_seconds,
    RuleKind condition = RuleKind::ABOVE,
    bool is_fault = true,
    T second_threshold = {}
) {
    const auto window_validation = validate_with_consteval<RuleConfigError>(
        [&] { return window_seconds > 0.0f; },
        RuleConfigError::INVALID_WINDOW,
        "time_accumulation requires a positive window"
    );
    if (!window_validation.has_value()) {
        return unexpected(window_validation.error());
    }

    if (warning_threshold.has_value()) {
        const auto warning_validation = validate_with_consteval<RuleConfigError>(
            [&] {
                if (condition == RuleKind::BELOW) {
                    return warning_threshold.value() >= fault_threshold;
                }
                return warning_threshold.value() <= fault_threshold;
            },
            RuleConfigError::INVALID_WARNING_THRESHOLD,
            "time_accumulation warning threshold must be valid with respect to fault threshold"
        );
        if (!warning_validation.has_value()) {
            return unexpected(warning_validation.error());
        }
    }

    return RuleDefinition<T>{TimeAccumulationRuleConfig<T>{
        .fault_threshold = fault_threshold,
        .warning_threshold = warning_threshold,
        .time_window_s = window_seconds,
        .condition_kind = condition,
        .is_fault = is_fault,
        .second_threshold = second_threshold,
    }};
}

} // namespace detail

namespace Rules {

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
time_accumulation(T threshold, float window_seconds, RuleKind condition, bool is_fault, T second_threshold = {}) {
    if (!(window_seconds > 0.0f)) {
        return unexpected(RuleConfigError::INVALID_WINDOW);
    }
    if (condition == RuleKind::RANGE && !(threshold <= second_threshold)) {
        return unexpected(RuleConfigError::INVALID_RANGE_THRESHOLDS);
    }
    return RuleDefinition<T>{TimeAccumulationRuleConfig<T>{
        .fault_threshold = threshold,
        .warning_threshold = nullopt,
        .time_window_s = window_seconds,
        .condition_kind = condition,
        .is_fault = is_fault,
        .second_threshold = second_threshold,
    }};
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> below(T threshold) {
    return RuleDefinition<T>{BelowRuleConfig<T>{.fault_threshold = threshold, .is_fault = true}};
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> below(T threshold, float window_seconds) {
    return time_accumulation(threshold, window_seconds, RuleKind::BELOW, true);
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> below_warning(T threshold) {
    return RuleDefinition<T>{BelowRuleConfig<T>{.fault_threshold = threshold, .is_fault = false}};
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> below_warning(T threshold, float window_seconds) {
    return time_accumulation(threshold, window_seconds, RuleKind::BELOW, false);
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> above(T threshold) {
    return RuleDefinition<T>{AboveRuleConfig<T>{.fault_threshold = threshold, .is_fault = true}};
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> above(T threshold, float window_seconds) {
    return time_accumulation(threshold, window_seconds, RuleKind::ABOVE, true);
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> above_warning(T threshold) {
    return RuleDefinition<T>{AboveRuleConfig<T>{.fault_threshold = threshold, .is_fault = false}};
}
template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> above_warning(T threshold, float window_seconds) {
    return time_accumulation(threshold, window_seconds, RuleKind::ABOVE, false);
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> range(T low, T high) {
    return detail::validate_range<T>(low, high, true);
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
range(T low, T high, float window_seconds) {
    return time_accumulation(low, window_seconds, RuleKind::RANGE, true, high);
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> range_warning(T low, T high) {
    return detail::validate_range<T>(low, high, false);
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
range_warning(T low, T high, float window_seconds) {
    return time_accumulation(low, window_seconds, RuleKind::RANGE, false, high);
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> equals(T value) {
    return RuleDefinition<T>{EqualsRuleConfig<T>{.expected = value}};
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> equals_warning(T value) {
    return RuleDefinition<T>{EqualsRuleConfig<T>{.expected = value, .is_fault = false}};
}
template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> equals(T value, float window_seconds) {
    return time_accumulation(value, window_seconds, RuleKind::EQUALS, true);
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
equals_warning(T value, float window_seconds) {
    return time_accumulation(value, window_seconds, RuleKind::EQUALS, false);
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> not_equals(T value, float window_seconds) {
    return time_accumulation(value, window_seconds, RuleKind::NOT_EQUALS, true);
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
not_equals_warning(T value, float window_seconds) {
    return time_accumulation(value, window_seconds, RuleKind::NOT_EQUALS, false);
}
template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> not_equals(T value) {
    return RuleDefinition<T>{NotEqualsRuleConfig<T>{.expected = value}};
}

template <EqualityComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError> not_equals_warning(T value) {
    return RuleDefinition<T>{NotEqualsRuleConfig<T>{.expected = value, .is_fault = false}};
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
time_accumulation(T fault_threshold, float window_seconds) {
    return detail::validate_time_accumulation<T>(
        fault_threshold,
        nullopt,
        window_seconds,
        RuleKind::ABOVE,
        true
    );
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
time_accumulation_below(T fault_threshold, float window_seconds) {
    return detail::validate_time_accumulation<T>(
        fault_threshold,
        nullopt,
        window_seconds,
        RuleKind::BELOW,
        true
    );
}

template <ComparableSample T>
constexpr expected<RuleDefinition<T>, RuleConfigError>
time_accumulation_above(T fault_threshold, float window_seconds) {
    return detail::validate_time_accumulation<T>(
        fault_threshold,
        nullopt,
        window_seconds,
        RuleKind::ABOVE,
        true
    );
}

} // namespace Rules
} // namespace Protections
