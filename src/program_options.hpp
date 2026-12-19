#ifndef N2I_PROGRAM_OPTIONS_HPP
#define N2I_PROGRAM_OPTIONS_HPP

#include <boost/program_options.hpp>

#include "types.hpp"

namespace n2i {

struct ProgramOptions {
  Path path;
};

ProgramOptions add_program_options(int argc, char **argv);

} // namespace n2i

#endif
