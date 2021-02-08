#include <iostream>

#include <glib.h>
#include <dlog.h>

#include "runner.hh"

int main() {
  std::cout << "main start" << std::endl;

  pkgmgr_server::Runner runner(10);

  return 0;
}
