#include "TestFramework.h"
#include <cstring>

int main(int Argc, char** Argv)
{
    int Failed = 0, Ran = 0;
    for (const TestCase& T : Registry())
    {
        if (Argc > 1 && T.Name.find(Argv[1]) == std::string::npos) { continue; }
        const int Before = Failures();
        T.Run();
        ++Ran;
        const bool bOk = Failures() == Before;
        Failed += bOk ? 0 : 1;
        std::printf("[%s] %s\n", bOk ? " OK " : "FAIL", T.Name.c_str());
    }
    std::printf("%d tes, %d gagal\n", Ran, Failed);
    return (Failed == 0 && Ran > 0) ? 0 : 1;
}
