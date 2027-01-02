#include "HALAL/Services/Diagnostics/Diagnostics.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"

#if defined(HAL_UART_MODULE_ENABLED) && !defined(SIM_ON)
#include "HALAL/Services/Communication/UART/UART.hpp"
#endif

namespace Diagnostics {

namespace {

#if defined(HAL_UART_MODULE_ENABLED) && !defined(SIM_ON)
class UartDiagnosticSink final : public DiagnosticSink {
public:
    bool publish(const DiagnosticRecord& record) override {
        if (!UART::printf_ready) {
            return false;
        }

        char description[Config::formatted_message_capacity + 1]{};
        DiagnosticFormatter::describe(record, description, sizeof(description));
        printf("%u: %s%s", std::to_underlying(record.severity), description, endl);
        return true;
    }
};
#endif

#ifdef STLIB_ETH
class OrderProtocolDiagnosticSink final : public DiagnosticSink {
public:
    explicit OrderProtocolDiagnosticSink(OrderProtocol* target = nullptr) { (void)target; }

    bool publish(const DiagnosticRecord& record) override {
        if (record.category == Category::PROTECTION_EVENT) {
            auto package = ST_LIB::ProtectionPacket::make(
                record.payload.protection.measurement_id,
                record.payload.protection.rule_kind,
                record.payload.protection.sample_encoding
            );
            bool delivered = ST_LIB::ProtectionPacket::tcp_client_send(
                package,
                &record.payload.protection.observed_value
            );
            return delivered;
        } else {
            uint16_t msg_id = ST_LIB::MessageKindValues.val.INFO;
            if (record.category == Category::RUNTIME_PANIC) {
                msg_id = ST_LIB::MessageKindValues.val.PANIC;
            } else if (record.severity == Severity::FAULT) {
                msg_id = ST_LIB::MessageKindValues.val.FAULT;
            } else if (record.severity == Severity::WARNING) {
                msg_id = ST_LIB::MessageKindValues.val.WARNING;
            }
            char description[Config::formatted_message_capacity + 1]{};
            DiagnosticFormatter::describe(record, description, sizeof(description));
            return ST_LIB::MessagePacket::create_message(msg_id, record.origin, description);
        }
    }
};
#endif

} // namespace

void Runtime::install_default_sinks() {
    if (defaults_installed) {
        return;
    }

#if defined(HAL_UART_MODULE_ENABLED) && !defined(SIM_ON)
    (void)Hub::emplace_sink<UartDiagnosticSink>();
#endif
    defaults_installed = true;
}

#ifdef STLIB_ETH
void install_ethernet_sink(OrderProtocol* target) {
    (void)Hub::emplace_sink<OrderProtocolDiagnosticSink>(target);
}
#endif

} // namespace Diagnostics
