#include "main.hpp"

#include "error.hpp"
#include "iwdg.hpp"
#include "time_base.hpp"

namespace app {

static void Setup() {
  iwdg.Setup();
  time_base.Setup();
  Error::Setup();
  // ...
}

static void Loop() {
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }

