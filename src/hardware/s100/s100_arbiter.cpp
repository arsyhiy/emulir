
#include "s100_bus_arbiter.hpp"

#include "s100_card.hpp"
#include <algorithm>

namespace altair::s100 {

bool BusArbiter::registerMaster(
    BusMaster& master,
    Priority priority
)
{
    const auto found = std::find_if(
        requests_.begin(),
        requests_.end(),
        [&master](const Request& request) {
            return request.master == &master;
        }
    );

    if (found != requests_.end()) {
        return false;
    }

    requests_.push_back({
        &master,
        priority,
        nextSequence_++
    });

    return true;
}


void BusArbiter::unregisterMaster(BusMaster& master)
{
    if (activeMaster_ == &master) {
        releaseBus();
    }

    std::erase_if(
        requests_,
        [&master](const Request& request) {
            return request.master == &master;
        }
    );
}


void BusArbiter::requestBus(BusMaster& master)
{
    const auto found = std::find_if(
        requests_.begin(),
        requests_.end(),
        [&master](const Request& request) {
            return request.master == &master;
        }
    );

    if (found == requests_.end()) {
        return;
    }

    if (activeMaster_ == &master) {
        return;
    }

    if (!master.requestsBus()) {
        return;
    }

    if (found->sequence == 0) {
        found->sequence = nextSequence_++;
    }
}


void BusArbiter::cancelRequest(BusMaster& master)
{
    if (activeMaster_ == &master) {
        releaseBus();
    }

    const auto found = std::find_if(
        requests_.begin(),
        requests_.end(),
        [&master](const Request& request) {
            return request.master == &master;
        }
    );

    if (found != requests_.end()) {
        found->sequence = 0;
    }
}


BusArbiter::Request* BusArbiter::selectNextRequest() noexcept
{
    Request* selected = nullptr;

    for (auto& request : requests_) {
        if (!request.master ||
            !request.master->requestsBus() ||
            request.sequence == 0)
        {
            continue;
        }

        if (!selected ||
            request.priority > selected->priority ||
            (request.priority == selected->priority &&
             request.sequence < selected->sequence))
        {
            selected = &request;
        }
    }

    return selected;
}


BusMaster* BusArbiter::arbitrate()
{
    if (activeMaster_) {
        return activeMaster_;
    }

    Request* request = selectNextRequest();

    if (!request) {
        return nullptr;
    }

    activeMaster_ = request->master;

    activeMaster_->onBusGranted();

    request->sequence = 0;

    return activeMaster_;
}


void BusArbiter::releaseBus()
{
    if (!activeMaster_) {
        return;
    }

    BusMaster* previousMaster = activeMaster_;

    activeMaster_ = nullptr;

    previousMaster->onBusReleased();
}


BusMaster* BusArbiter::activeMaster() const noexcept
{
    return activeMaster_;
}


bool BusArbiter::hasRequests() const noexcept
{
    return std::any_of(
        requests_.begin(),
        requests_.end(),
        [](const Request& request) {
            return request.master &&
                   request.master->requestsBus() &&
                   request.sequence != 0;
        }
    );
}


void BusArbiter::reset()
{
    releaseBus();

    for (auto& request : requests_) {
        request.sequence = 0;
    }

    nextSequence_ = 1;
}

} // namespace altair::s100
