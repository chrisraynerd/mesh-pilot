#include "weather_http.h"
#include <cstdio>
int main(){bool ok=weather_http::selfTest();puts(ok?"Bounded weather HTTP checks passed":"Weather HTTP FAILED");return ok?0:1;}
