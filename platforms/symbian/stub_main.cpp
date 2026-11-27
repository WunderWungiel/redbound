// Temporary entry point (plan Task 2): lets redbound.pro link all of KA3D
// with GCCE before the real app exists. Replaced by app/main.cpp in Task 5.
#include <lang/String.h>

int main(int, char**)
{
    // Reference one KA3D symbol so the linker keeps the library code honest.
    lang::String s("redbound");
    return s.length() == 8 ? 0 : 1;
}
