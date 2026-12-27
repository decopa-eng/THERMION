#include <sodium.h>
#include <cstdio>
int candidate_sodium_vectors() noexcept;
int main(){
    std::printf("THERMION_SODIUM_NATIVE_VERSION %s\n",sodium_version_string());
    return candidate_sodium_vectors();
}
