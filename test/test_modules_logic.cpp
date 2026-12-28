#include <vector>

#include "check.h"
#include "modules_logic.h"

static void testFirstStart() {
  ModulePlan p = planModules(0, LD2412 | SHT41);
  CHECK(p.ready && p.save && p.list == 5 && p.faults == 0);
}

static void testFirstBare() {
  ModulePlan p = planModules(0, 0);
  CHECK(!p.ready && !p.save && p.faults == (LD2412 | SHT41));
}

static void testFirstWithoutRadar() {
  ModulePlan p = planModules(0, SHT41 | BH1750);
  CHECK(!p.ready && !p.save && p.faults == LD2412);
}

static void testLooseCable() {
  ModulePlan p = planModules(LD2412 | SHT41 | BH1750, LD2412 | SHT41);
  CHECK(p.ready && !p.save && p.list == (LD2412 | SHT41 | BH1750) && p.faults == BH1750);
}

static void testNewModule() {
  ModulePlan p = planModules(LD2412 | SHT41, LD2412 | SHT41 | SCD41);
  CHECK(p.ready && !p.save && p.list == (LD2412 | SHT41) && p.faults == 0);
}

static void testOrder() {
  CHECK(endpointsFor(LD2412 | SHT41 | BH1750 | SCD41, true) ==
        (std::vector<Ep>{Ep::Room, Ep::Temperature, Ep::Humidity, Ep::Light, Ep::Close, Ep::Air}));
}

static void testOrderSmall() {
  CHECK(endpointsFor(LD2412 | SHT41, false) == (std::vector<Ep>{Ep::Room, Ep::Temperature, Ep::Humidity}));
}

int main() {
  testFirstStart();
  testFirstBare();
  testFirstWithoutRadar();
  testLooseCable();
  testNewModule();
  testOrder();
  testOrderSmall();
  return checkResult();
}
