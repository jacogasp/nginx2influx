#include "program_options.hpp"

#include <boost/program_options.hpp>
#include <cstdlib>
#include <iostream>
#include <string>

namespace po = boost::program_options;

namespace n2i {

ProgramOptions add_program_options(int argc, char **argv) {
  po::options_description desc{"Allowed options"};
  desc.add_options()                   //
      ("help", "produce help message") //
      ("file", po::value<std::string>(), "log file");
  po::variables_map vm;
  po::store(po::parse_command_line(argc, argv, desc), vm);
  po::notify(vm);

  if (vm.count("help")) {
    std::cout << desc << '\n';
    std::exit(EXIT_SUCCESS);
  }

  if (!vm.count("file")) {
    std::println("  --file options is required");
    std::exit(EXIT_FAILURE);
  }
  Path path{vm["file"].as<std::string>()};
  return {.path = path};
}
} // namespace n2i
