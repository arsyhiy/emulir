#include "cli/cli_options.hpp"
#include "machinebuilder/machine_builder.hpp"
#include "profile/profile.hpp"
#include "runtime/runtime.hpp"

using namespace altair;
#include <exception>
#include <iostream>
#include <utility>

int main(int argc, char *argv[]) {
  try {
    const Options options = parseArguments(argc, argv);
    Profile profile = makeProfile(options);

    auto machine = buildMachine(profile.config);

    Runtime runtime(std::move(machine), std::move(profile));
    runtime.runFrontPanel();
    runtime.runFrontPanel();

    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal error: " << e.what() << '\n';
    return 1;
  }
}
