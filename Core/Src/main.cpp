#include "main.hpp"

#include "time_base.hpp"

namespace app {

static void Setup() {
  time_base.Setup();
  // ...
}

static void Loop() {
  // ...
}

}  // namespace app

void AppSetup() { app::Setup(); }

void AppLoop() { app::Loop(); }
