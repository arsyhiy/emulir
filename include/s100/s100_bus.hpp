#pragma once

#include "s100/s100_cards.hpp"
#include "s100/s100_bus_master.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace altair::s100 {

class S100Bus {
public:
    static constexpr std::size_t DEFAULT_SLOT_COUNT = 8;

    explicit S100Bus(
        std::size_t slotCount = DEFAULT_SLOT_COUNT
    );

    // Card management
    [[nodiscard]] bool installCard(
        std::size_t slot,
        std::unique_ptr<S100Card> card
    );

    [[nodiscard]] std::unique_ptr<S100Card> removeCard(
        std::size_t slot
    );

    [[nodiscard]] S100Card* cardInSlot(
        std::size_t slot
    ) noexcept;

    [[nodiscard]] std::size_t slotCount() const noexcept;


    // Memory cycles
    [[nodiscard]] std::uint8_t readMemory(
        std::uint16_t address
    );

    void writeMemory(
        std::uint16_t address,
        std::uint8_t value
    );

    // I/O cycles
    [[nodiscard]] std::uint8_t input(
        std::uint8_t port
    );

    void output(
        std::uint8_t port,
        std::uint8_t value
    );

    // Bus master management
    [[nodiscard]] bool requestBus(
        BusMaster& master
    );

    void releaseBus(
        BusMaster& master
    );

    [[nodiscard]] bool hasBusOwnership(
        const BusMaster& master
    ) const noexcept;

    // Execute pending bus request.
    void processBusRequests();

    void setSenseSwitches(std::uint8_t value) noexcept;

    void reset();

private:
    [[nodiscard]] MemoryCard* findMemoryCard(
        std::uint16_t address
    );

    [[nodiscard]] IOCard* findIOCard(
        std::uint8_t port
    );
private:
    std::vector<std::unique_ptr<S100Card>> slots_;

    std::uint8_t senseSwitches_{0xFF};
    BusMaster* activeMaster_{nullptr};
};

} // namespace altair::s100

// #pragma once
// 
// #include "s100_card.hpp"
// #include "bus_master.hpp"
// #include "bus_timing.hpp"
// 
// #include <cstddef>
// #include <cstdint>
// #include <memory>
// #include <vector>
// 
// namespace altair::s100 {
// 
// class S100Bus {
// public:
//     static constexpr std::size_t DEFAULT_SLOT_COUNT = 8;
// 
//     explicit S100Bus(
//         std::size_t slotCount = DEFAULT_SLOT_COUNT
//     );
// 
//     S100Bus(const S100Bus&) = delete;
//     S100Bus& operator=(const S100Bus&) = delete;
// 
//     // Card management
//     bool installCard(
//         std::size_t slot,
//         std::unique_ptr<S100Card> card
//     );
// 
//     std::unique_ptr<S100Card> removeCard(
//         std::size_t slot
//     );
// 
//     S100Card* cardInSlot(
//         std::size_t slot
//     ) noexcept;
// 
//     // Memory cycles
//     std::uint8_t readMemory(std::uint16_t address);
//     void writeMemory(std::uint16_t address, std::uint8_t value);
// 
//     // I/O cycles
//     std::uint8_t input(std::uint8_t port);
//     void output(std::uint8_t port, std::uint8_t value);
// 
//     // Bus arbitration: HOLD / HLDA
//     bool requestBus(BusMaster& master);
//     bool grantBusAtBoundary();
//     void releaseBus(BusMaster& master);
// 
//     [[nodiscard]] bool busGranted() const noexcept;
//     [[nodiscard]] BusMaster* currentMaster() const noexcept;
// 
//     // DMA access
//     std::uint8_t dmaReadMemory(BusMaster& master, std::uint16_t address);
//     void dmaWriteMemory(BusMaster& master, std::uint16_t address,
//                         std::uint8_t value);
// 
//     // Interrupts
//     void requestInterrupt(std::size_t slot, std::uint8_t vector);
//     void clearInterrupt(std::size_t slot);
// 
//     [[nodiscard]] bool interruptPending() const noexcept;
//     [[nodiscard]] std::uint8_t acknowledgeInterrupt();
// 
//     // Signals and timing
//     [[nodiscard]] const S100Signals& signals() const noexcept;
//     [[nodiscard]] const BusTiming& timing() const noexcept;
// 
//     void reset();
// 
// private:
//     MemoryCard* findMemoryCard(std::uint16_t address);
//     IOCard* findIOCard(std::uint8_t port);
// 
//     void beginCycle(BusCycleType type, std::uint16_t address,
//                     std::uint8_t data = 0);
// 
//     void finishCycle(const S100Card* card, BusCycleType type,
//                      std::uint16_t address);
// 
//     void clearCycleSignals() noexcept;
// 
// private:
//     std::vector<std::unique_ptr<S100Card>> slots_;
// 
//     S100Signals signals_{};
//     BusTiming timing_{};
// 
//     BusMaster* pendingMaster_{nullptr};
//     BusMaster* currentMaster_{nullptr};
// 
//     std::vector<bool> interruptRequests_;
//     std::vector<std::uint8_t> interruptVectors_;
// };
// 
// } // namespace altair::s100




// #pragma once
// 
// #include "s100_card.hpp"
// 
// #include <cstddef>
// #include <cstdint>
// #include <memory>
// #include <vector>
// 
// namespace altair::s100 {
// 
// class S100Bus {
// public:
//     static constexpr std::size_t DEFAULT_SLOT_COUNT = 8;
// 
//     explicit S100Bus(
//         std::size_t slotCount = DEFAULT_SLOT_COUNT
//     );
// 
//     ~S100Bus() = default;
// 
//     S100Bus(const S100Bus&) = delete;
//     S100Bus& operator=(const S100Bus&) = delete;
// 
//     // Card management
//     [[nodiscard]] bool installCard(
//         std::size_t slot,
//         std::unique_ptr<S100Card> card
//     );
// 
//     [[nodiscard]] std::unique_ptr<S100Card> removeCard(
//         std::size_t slot
//     );
// 
//     [[nodiscard]] S100Card* cardInSlot(
//         std::size_t slot
//     ) noexcept;
// 
//     [[nodiscard]] const S100Card* cardInSlot(
//         std::size_t slot
//     ) const noexcept;
// 
//     [[nodiscard]] std::size_t slotCount() const noexcept;
// 
//     // Memory cycles
//     [[nodiscard]] std::uint8_t readMemory(
//         std::uint16_t address
//     );
// 
//     void writeMemory(
//         std::uint16_t address,
//         std::uint8_t value
//     );
// 
//     // I/O cycles
//     [[nodiscard]] std::uint8_t input(
//         std::uint8_t port
//     );
// 
//     void output(
//         std::uint8_t port,
//         std::uint8_t value
//     );
// 
//     // Reset all installed cards
//     void reset();
// 
// private:
//     [[nodiscard]] MemoryCard* findMemoryCard(
//         std::uint16_t address
//     );
// 
//     [[nodiscard]] IOCard* findIOCard(
//         std::uint8_t port
//     );
// 
// private:
//     std::vector<std::unique_ptr<S100Card>> slots_;
// };
// 
// } // namespace altair::s100
