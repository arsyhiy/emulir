

#include "frontpanel.hpp"

#include <stdexcept>

namespace altair {

FrontPanel::FrontPanel(
    s100::S100Bus& bus,
    PowerSupply& powerSupply
)
    : bus_(bus),
      powerSupply_(powerSupply)
{
}

void FrontPanel::setAddressSwitches(
    std::uint16_t address
) noexcept
{
    addressSwitches_ = address;
}

std::uint16_t FrontPanel::addressSwitches() const noexcept
{
    return addressSwitches_;
}

void FrontPanel::setDataSwitches(
    std::uint8_t data
) noexcept
{
    dataSwitches_ = data;
}

std::uint8_t FrontPanel::dataSwitches() const noexcept
{
    return dataSwitches_;
}

void FrontPanel::ensurePowered() const
{
    if (!powerSupply_.isPowered()) {
        throw std::logic_error(
            "Altair 8800 is not powered on"
        );
    }
}

void FrontPanel::examine()
{
    ensurePowered();

    addressDisplay_ = addressSwitches_;

    dataDisplay_ = bus_.readMemory(
        addressSwitches_
    );
}

void FrontPanel::deposit()
{
    ensurePowered();

    addressDisplay_ = addressSwitches_;
    dataDisplay_ = dataSwitches_;

    bus_.writeMemory(
        addressSwitches_,
        dataSwitches_
    );
}

void FrontPanel::powerOn() noexcept
{
    powerSupply_.powerOn();
}

void FrontPanel::powerOff() noexcept
{
    powerSupply_.powerOff();
}

std::uint16_t FrontPanel::addressDisplay() const noexcept
{
    return addressDisplay_;
}

std::uint8_t FrontPanel::dataDisplay() const noexcept
{
    return dataDisplay_;
}

void FrontPanel::reset() noexcept
{
    addressSwitches_ = 0;
    dataSwitches_ = 0;

    addressDisplay_ = 0;
    dataDisplay_ = 0;
}

} // namespace altair


// #include "front_panel.hpp"
// 
// namespace altair {
// 
// FrontPanel::FrontPanel(
//     s100::S100Bus& bus,
//     MachineControl& machine
// )
//     : bus_(bus),
//       machine_(machine)
// {
// }
// 
// void FrontPanel::setAddress(
//     std::uint16_t address
// ) noexcept
// {
//     addressRegister_ = address;
// }
// 
// void FrontPanel::setData(
//     std::uint8_t data
// ) noexcept
// {
//     dataRegister_ = data;
// }
// 
// std::uint16_t FrontPanel::address() const noexcept
// {
//     return addressRegister_;
// }
// 
// std::uint8_t FrontPanel::data() const noexcept
// {
//     return dataRegister_;
// }
// 
// std::uint8_t FrontPanel::examine()
// {
//     dataRegister_ = bus_.readMemory(addressRegister_);
//     return dataRegister_;
// }
// 
// void FrontPanel::deposit()
// {
//     bus_.writeMemory(addressRegister_, dataRegister_);
// }
// 
// void FrontPanel::run()
// {
//     machine_.run();
// }
// 
// void FrontPanel::stop()
// {
//     machine_.stop();
// }
// 
// void FrontPanel::singleStep()
// {
//     machine_.singleStep();
// }
// 
// void FrontPanel::reset()
// {
//     machine_.reset();
// }
// 
// } // namespace altair
