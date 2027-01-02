#include "tls_linux/main/board_sensor_evidence_checks.hpp"
#include <cstdio>
int main(){
    unsigned passed=0,total=0;
    thm::qualification::board_sensor_checks::run([&](bool ok,char const* reason){
        ++total;if(ok)++passed;else std::fprintf(stderr,"FAIL %s\n",reason);
    });
    std::printf("THERMION_BOARD_SENSOR_EVIDENCE %u/%u\n",passed,total);
    return passed==total&&total==33?0:1;
}
