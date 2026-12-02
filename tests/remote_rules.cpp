#include "remote_tools.h"
#include <cstdio>
int main(){bool ok=remote_tools::selfTest();std::puts(ok?"Remote health, neighbours and trace checks passed":"Remote checks FAILED");return ok?0:1;}
