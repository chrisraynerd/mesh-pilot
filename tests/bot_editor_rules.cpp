#include "bot_editor_tools.h"
#include <cstdio>
int main(){bool ok=bot_edit::selfTest();std::puts(ok?"Bot editor aliases and templates passed":"Bot editor FAILED");return ok?0:1;}
