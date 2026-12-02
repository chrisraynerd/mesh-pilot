#include "extra_tools.h"
#include <cstdio>
int main(){bool ok=extra::selfTest();puts(ok?"Quick text, archive and alert rules passed":"Extra rules FAILED");return ok?0:1;}
