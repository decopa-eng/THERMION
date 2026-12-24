#include "R030-shared.hpp"
#include <cstdio>
int make_value() noexcept {return 37;}
int main(){std::printf("%d %d\n",observed,payload);return payload==37&&(observed==0||observed==37)?0:1;}
