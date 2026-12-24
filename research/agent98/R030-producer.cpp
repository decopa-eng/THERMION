#include "R030-shared.hpp"
#ifdef CONSTANT_PROVIDER
constinit int payload=37;
#else
int payload=make_value();
#endif
int read_value() noexcept {return payload;}
