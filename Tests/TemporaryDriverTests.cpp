#include "Driver/Temporary.h"
#include <iostream>
#include <string>

namespace
{
    struct Session
    {
        char fail;
        bool failRemoval;
        std::string calls;
        void invoke(char c)
        {
            calls.push_back(c);
            if (fail == c) throw 5UL;
        }
        void check() { invoke('V'); }
        void stage() { invoke('S'); }
        void connect() { invoke('C'); }
        void hold() { invoke('H'); }
        void disconnect() { calls.push_back('D'); }
        void cleanup()
        {
            calls.push_back('R');
            if (failRemoval) throw 32UL;
        }
    };

    bool check(char fail, bool busy, const char* expected, parallax_driver::Step step)
    {
        Session fake { fail, busy, {} };
        const auto result = parallax_driver::runTemporary(fake);
        return fake.calls == expected && result.step == step
            && result.failure == (fail ? 5UL : 0UL) && result.cleanup == (busy ? 32UL : 0UL);
    }
}

int main()
{
    using parallax_driver::Step;
    if (!check('V', false, "V", Step::check) || !check('S', false, "VS", Step::stage)
        || !check('C', false, "VSCDR", Step::connect) || !check('H', false, "VSCHDR", Step::ready)
        || !check('C', true, "VSCDR", Step::connect) || !check(0, true, "VSCHDR", Step::closed)
        || !check(0, false, "VSCHDR", Step::closed)) return 1;
    std::cout << "TEMPORARY_MIC_OK cases=7 simulated\n";
    return 0;
}
