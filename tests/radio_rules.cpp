#include "radio_tools.h"
#include <cstdio>
int main(){bool ok=radio_tools::selfTest();puts(ok?"Radio setup, admin bounds and telemetry checks passed":"Radio rules FAILED");return ok?0:1;}
