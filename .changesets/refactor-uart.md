release: minor
summary: Refactor UART into modern UARTDomain with DMA, circular RX, receive-to-idle, and error diagnostics

Adds modern UARTDomain to ST_LIB::Board supporting all 10 STM32H723ZG UART instances, unified blocking/DMA APIs, lock-free circular reception, variable-length receive-to-idle, dynamic baudrate reconfiguration, and detailed hardware error counters.
